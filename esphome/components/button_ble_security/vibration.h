#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>

namespace vibration {
constexpr unsigned N = 256, SLOTS = 32, PARTS = 16;
struct XYZ { int16_t v[3]; };
struct Record {
  uint32_t seq{}, boot{}, epoch{}, start_ms{}, clip_ms{}, windows{}, active{}, gaps{}, clipped{};
  float rms[3]{}, peak{}, hz{};
  float bands[4]{};
  uint32_t manual{};
  XYZ raw[N]{};
};
static_assert(sizeof(XYZ) == 6 && sizeof(Record) < 1700);

// FNV-1a on the ordered clip bytes detects incomplete or mixed exports.
inline uint32_t checksum(const Record &r) {
  uint32_t hash=2166136261U;
  for (const auto &point:r.raw) for (int16_t v:point.v) {
    hash=(hash^uint8_t(uint16_t(v)>>8))*16777619U;
    hash=(hash^uint8_t(v))*16777619U;
  }
  return hash;
}

// One HA state per packet, below the 255-character limit. The clip is big-endian XYZ.
inline std::string packet(const Record &r, unsigned part) {
  char line[248];
  int n = snprintf(line, sizeof(line), "VB1|%08x|%u|%u|", unsigned(r.boot), unsigned(r.seq), part);
  if (part == PARTS) {
    snprintf(line+n,sizeof(line)-n,"%u|%u|%u|%u|%u|%u|%u|%.3f|%.3f|%.3f|%.3f|%.3f|%.3f|%.3f|%.3f|%.3f|%u|%u",
             unsigned(r.epoch),unsigned(r.start_ms),unsigned(r.clip_ms),unsigned(r.windows),
             unsigned(r.active),unsigned(r.gaps),unsigned(r.clipped),
             r.rms[0],r.rms[1],r.rms[2],r.peak,r.hz,r.bands[0],r.bands[1],r.bands[2],
             r.bands[3],unsigned(r.manual),unsigned(checksum(r)));
  } else if (part < PARTS) {
    constexpr char hex[] = "0123456789abcdef";
    for (unsigned i=part*16;i<(part+1)*16;i++)
      for (int16_t v : r.raw[i].v)
        for (int j=12;j>=0;j-=4) line[n++]=hex[(uint16_t(v)>>j)&15];
    line[n]=0;
  } else return {};
  return line;
}

class Analyzer {
 public:
  Record record{};
  unsigned count{};
  uint32_t window_ms{};
  void gap() { count=0; record.gaps++; }
  void clear() {
    count=0;
    quiet_=0;
    record=Record{};
    std::fill_n(power_,N/2,0.f);
    std::fill_n(sum_,3,0.f);
  }
  // Returns true at a block boundary or when a manual capture is ready.
  bool sample(XYZ point, uint32_t ms, uint32_t epoch, bool capture) {
    if (!count) window_ms=ms;
    window_[count++]=point;
    if (count < N) return false;
    count=0;
    if (!record.windows) {
      record.start_ms=window_ms;
      record.epoch=epoch>3 ? epoch-3 : 0;
    }
    record.windows++;
    float mean[3]{}, energy[3]{}, peak2=0;
    for (const auto &p:window_) for (int k=0;k<3;k++) mean[k]+=p.v[k]/float(N);
    for (const auto &p:window_) {
      float total=0;
      bool clipped=false;
      for (int k=0;k<3;k++) {
        float a=(p.v[k]-mean[k])*(1000.f/16384.f);
        energy[k]+=a*a;
        total+=a*a;
        clipped |= p.v[k]==32767 || p.v[k]==-32768;
      }
      record.clipped+=clipped;
      peak2=std::max(peak2,total);
    }
    if (capture || (energy[0]+energy[1]+energy[2]) >= N*36.f) {
      record.manual=capture;
      record.active++;
      quiet_=0;
      if (record.active==1 || peak2>record.peak*record.peak) {
        record.peak=std::sqrt(peak2);
        record.clip_ms=window_ms;
        std::copy_n(window_,N,record.raw);
      }
      for(int k=0;k<3;k++) {
        sum_[k]+=energy[k];
        record.rms[k]=std::sqrt(sum_[k]/(N*record.active));
        spectrum(k,mean[k]);
      }
      // Single-sided RMS from the periodogram, normalized by Hann window energy.
      constexpr unsigned edges[] = {3,11,21,36,52};
      for (unsigned band=0;band<4;band++) {
        float total=0;
        for (unsigned i=edges[band];i<edges[band+1];i++) total+=power_[i];
        record.bands[band]=std::sqrt(2*total/(N*0.375f*(N-1)*record.active))*(1000.f/16384.f);
      }
      unsigned best=3;
      for (unsigned i=4;i<=51;i++) if (power_[i]>power_[best]) best=i;
      record.hz=power_[best]>0 ? best*(100.f/N) : 0;
    } else if (record.active) quiet_++;
    return capture || record.windows>=117 || (record.active && quiet_>=12);
  }
 private:
  unsigned quiet_{};
  XYZ window_[N]{};
  float sum_[3]{}, power_[N/2]{}, re_[N], im_[N];
  // Hann window, radix-2 FFT. Sum power spectra across axes and active windows.
  void spectrum(int axis,float mean) {
    constexpr float tau=6.28318530718f;
    unsigned j=0;
    for(unsigned i=0;i<N;i++) {
      re_[j]=(window_[i].v[axis]-mean)*(.5f-.5f*std::cos(tau*i/(N-1)));
      im_[j]=0;
      unsigned bit=N/2;
      for (;bit && (j&bit);bit>>=1) j^=bit;
      j^=bit;
    }
    for(unsigned len=2;len<=N;len*=2) {
      float wr=std::cos(tau/len), wi=-std::sin(tau/len);
      for(unsigned i=0;i<N;i+=len) {
        float a=1,b=0;
        for(unsigned k=i;k<i+len/2;k++) {
          unsigned h=k+len/2;
          float x=a*re_[h]-b*im_[h], y=a*im_[h]+b*re_[h];
          re_[h]=re_[k]-x; im_[h]=im_[k]-y;
          re_[k]+=x; im_[k]+=y;
          float old=a;
          a=old*wr-b*wi; b=old*wi+b*wr;
        }
      }
    }
    for(unsigned i=3;i<=51;i++) power_[i]+=re_[i]*re_[i]+im_[i]*im_[i];
  }
};
}  // namespace vibration
