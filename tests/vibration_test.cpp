// g++ -std=c++17 -Itests/ride_stubs tests/vibration_test.cpp -o /tmp/vtest && /tmp/vtest
#include "../esphome/components/button_ble_security/ride_log.h"
#include <cassert>
#include <iostream>
using namespace vibration;
struct Bus {
  unsigned counter=0;
  bool fail=false;
  int write(uint8_t addr,const uint8_t*,unsigned){assert(addr==0x68);return 0;}
  int write_readv(uint8_t addr,uint8_t* reg,unsigned,uint8_t* out,unsigned n){
    assert(addr==0x68);
    if(fail)return 1;
    if(*reg==0x72){out[0]=0;out[1]=40;return 0;}
    assert(*reg==0x74 && n==40);
    for(unsigned i=0;i<5;i++){
      const int16_t v=std::lround(1638*std::sin((counter++%8)*3.14159265359/4));
      out[0]=uint16_t(v)>>8;out[1]=v&255;out[2]=0;out[3]=0;
      out[4]=64;out[5]=0;out[6]=37;out[7]=19;out+=8;
    }
    return 0;
  }
} bus;
void run(RideLog &log, unsigned times){
  while(times--){esphome::tick+=50;log.tick(&bus,esphome::tick,1797343200+esphome::tick/1000);}
}
int main(int argc,char**){
  Analyzer a;
  for(unsigned i=0;i<117*N;i++) assert(a.sample({{0,0,16384}},i*10,0,false)==(i==117*N-1));
  assert(a.record.active==0);
  a.clear();
  for(unsigned i=0;i<N;i++) a.sample({{0,0,16384}},i*10,0,true);
  assert(a.record.active==1 && a.record.peak==0 && !a.record.epoch);
  a.clear();
  for(unsigned i=0;i<117*N;i++) {
    XYZ v{{0, int16_t(std::lround(1638*std::sin((i%8)*3.14159265359/4))),16384}};
    assert(a.sample(v,i*10,0,false)==(i==117*N-1));
  }
  assert(a.record.hz==12.5 && std::abs(a.record.bands[2]-70.7)<0.2 && a.record.bands[1]<0.1);
  assert(!a.record.manual && a.record.active==117);
  RideLog log;
  run(log,53);
  assert(std::abs(log.rms()-70.71)<0.1 && std::abs(log.peak()-100)<0.1 && log.hz()==12.5);
  log.stop(&bus);
  assert(log.pending()==1);
  RideLog fresh;
  assert(fresh.open() && fresh.pending()==1);
  for(unsigned i=0;i<5;i++)fresh.next(true);
  assert(fresh.next(false).empty());
  int packets=0;
  if(argc>1)std::cout<<"entity_id,state,last_changed\n";
  for(unsigned i=0;i<23;i++){
    auto p=fresh.next(true);
    if(p.empty())continue;
    assert(p.size()<=255 && p.find("VB1|00003039|1|"+std::to_string(packets)+"|")==0);
    if(argc>1)std::cout<<"sensor.test_vibration_archive,"<<p<<",2026-12-15T12:00:00Z\n";
    packets++;
  }
  assert(packets==17 && !fresh.pending());
  fresh.replay();assert(fresh.pending()==1);
  run(fresh,1);
  for(unsigned i=0;i<35;i++){fresh.capture(&bus);run(fresh,52);}
  assert(fresh.pending()==32 && store.size()==33);
  RideLog next;
  assert(next.open() && next.pending()==32);
  for(int i=0;i<4;i++)next.next(true);
  assert(next.next(true).find("|5|0|")!=std::string::npos);
  free_entries=900;
  fresh.capture(&bus);run(fresh,52);
  assert(std::string(fresh.status())=="Storage error");
  bus.fail=true;run(next,2);assert(std::string(next.status())=="FIFO error");
  std::cerr<<"Vibration, storage and transfer tests passed\n";
}
