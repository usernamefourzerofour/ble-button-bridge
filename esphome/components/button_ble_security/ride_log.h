#pragma once
#include "vibration.h"
#include "nvs.h"
#include "esp_random.h"
#include "esphome/core/hal.h"

namespace vibration {
class RideLog {
 public:
  // 32 bounded NVS keys. Never erase/repartition shared storage or modify ESPHome preferences.
  bool open() {
    if (handle_) return true;
    if (nvs_open("ride_v1",NVS_READWRITE,&handle_)!=ESP_OK) return false;
    boot_=esp_random();
    for(unsigned i=0;i<SLOTS;i++) {
      if (load(i)) latest_=std::max(latest_,tx_.seq);
    }
    nvs_get_u32(handle_,"sent",&sent_);
    sent_=std::min(sent_,latest_);
    return true;
  }
  unsigned pending() const { return std::min<unsigned>(SLOTS,latest_-sent_); }
  void replay() {
    if (!open()) return;
    sent_=latest_>SLOTS ? latest_-SLOTS : 0;
    part_=0;
  }
  template<class Bus> void capture(Bus *bus) {
    if (!running_) return;
    flush();
    capture_=true;
    reset_fifo(bus);
  }
  const char *status() const {
    if (storage_error_) return "Storage error";
    if (sensor_error_) return "FIFO error";
    if (!running_) return "Idle";
    if (capture_) return "Capturing";
    return data_.record.gaps ? "Recording with gaps" : "Recording";
  }
  float rms() const { return rms_; }
  float peak() const { return peak_; }
  float hz() const { return hz_; }
  template<class Bus> void stop(Bus *bus) {
    if (!running_) return;
    running_=false;
    capture_=false;
    put(bus,0x23,0);
    put(bus,0x6A,0);
    flush();
  }
  template<class Bus> void tick(Bus *bus,uint32_t now,uint32_t epoch) {
    if (epoch) { clock_s_=epoch; clock_ms_=now; }
    if (!running_) {
      if (!open()) { storage_error_=true; return; }
      running_=true;
      reset_fifo(bus);
      return;
    }
    if (sensor_error_) {
      if (uint32_t(now-retry_)>=2000) reset_fifo(bus);
      return;
    }
    // MPU6886 DS-000193 section 8.23: accel FIFO includes the two temperature bytes.
    uint8_t bytes[96];
    if (!read(bus,0x72,bytes,2)) { lost(bus,now); return; }
    unsigned count=(unsigned(bytes[0])<<8)|bytes[1];
    if (count>=960 || now-last_read_>1100) { lost(bus,now); return; }
    unsigned frames=count/8;
    if (!frames) return;
    last_read_=now;
    // Drain at most twelve frames per pass to bound the I2C work.
    unsigned n=std::min(frames,12U);
    if (!read(bus,0x74,bytes,n*8)) { lost(bus,now); return; }
    for (unsigned j=0;j<n;j++) {
      XYZ v;
      for(unsigned k=0;k<3;k++) {
        const auto *p=&bytes[8*j+2*k];
        v.v[k]=int16_t((uint16_t(p[0])<<8)|p[1]);
      }
      uint32_t ms=now-10*(frames-j-1);
      if (data_.count==N-1 && (ms-data_.window_ms<2300 || ms-data_.window_ms>2800)) {
        lost(bus,now);
        return;
      }
      bool done=data_.sample(v,ms,epoch,capture_);
      if (data_.count==0) {
        const Record &r=data_.record;
        rms_=std::sqrt(r.rms[0]*r.rms[0]+r.rms[1]*r.rms[1]+r.rms[2]*r.rms[2]);
        peak_=r.peak; hz_=r.hz;
      }
      if (done) { flush(); capture_=false; }
    }
  }
  // Home Assistant Recorder stores each packet as a separate state. Retain the last
  // 32 records for manual replay because state delivery has no Recorder acknowledgement.
  std::string next(bool connected) {
    if (!connected) { part_=0; stable_=0; return {}; }
    if (stable_<4) { ++stable_; return {}; }
    if (!open() || !pending()) return {};
    if (!part_) {
      uint32_t first=latest_-pending()+1;
      if (!load(first%SLOTS) || tx_.seq!=first) {
        storage_error_=true;
        sent_=first;
        return {};
      }
    }
    if (part_<=PARTS) {
      // Only backfill wall time within this boot, never from another trip.
      if (!tx_.epoch && tx_.boot==boot_ && clock_s_ && clock_ms_-tx_.start_ms<86400000U)
        tx_.epoch=clock_s_-(clock_ms_-tx_.start_ms)/1000U;
      return packet(tx_,part_++);
    }
    sent_=tx_.seq;
    part_=0;
    if (nvs_set_u32(handle_,"sent",sent_)!=ESP_OK || nvs_commit(handle_)!=ESP_OK)
      storage_error_=true;
    return {};
  }
 private:
  Analyzer data_{};
  Record tx_{};
  nvs_handle_t handle_{};
  uint32_t latest_{},sent_{},boot_{},last_read_{},retry_{};
  unsigned part_{}, stable_{};
  uint32_t clock_s_{}, clock_ms_{};
  bool running_{},capture_{},sensor_error_{},storage_error_{};
  float rms_{},peak_{},hz_{};
  bool load(unsigned slot) {
    char key[12]; snprintf(key,sizeof(key),"r%02u",slot);
    size_t size=sizeof(tx_);
    return nvs_get_blob(handle_,key,&tx_,&size)==ESP_OK && size==sizeof(tx_) &&
           tx_.seq && tx_.seq%SLOTS==slot;
  }
  void flush() {
    Record &r=data_.record;
    if (r.active) {
      r.seq=latest_+1;
      r.boot=boot_;
      char key[12]; snprintf(key,sizeof(key),"r%02u",unsigned(r.seq%SLOTS));
      nvs_stats_t stats{};
      storage_error_=nvs_get_stats(nullptr,&stats)!=ESP_OK || stats.free_entries<1100 ||
                     nvs_set_blob(handle_,key,&r,sizeof(r))!=ESP_OK || nvs_commit(handle_)!=ESP_OK;
      if (!storage_error_) latest_=r.seq;
    }
    data_.clear();
  }
  template<class Bus> bool read(Bus *bus,uint8_t reg,uint8_t *buf,unsigned len) {
    return bus->write_readv(0x68,&reg,1,buf,len)==0;
  }
  template<class Bus> bool put(Bus *bus,uint8_t reg,uint8_t value) {
    uint8_t bytes[]={reg,value};
    return bus->write(0x68,bytes,2)==0;
  }
  template<class Bus> void reset_fifo(Bus *bus) {
    last_read_=retry_=esphome::millis();
    sensor_error_=!put(bus,0x23,0) || !put(bus,0x6A,0) || !put(bus,0x6A,4) ||
                  !put(bus,0x6A,0x40) || !put(bus,0x23,0x08);
  }
  template<class Bus> void lost(Bus *bus,uint32_t now) {
    data_.gap();
    reset_fifo(bus);
    sensor_error_=true;
    retry_=now;
  }
};
}  // namespace vibration
