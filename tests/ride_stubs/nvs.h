#pragma once
#include <map>
#include <vector>
#include <string>
#include <cstring>
using nvs_handle_t=unsigned;
struct nvs_stats_t { unsigned free_entries; };
constexpr int NVS_READWRITE=1, ESP_OK=0;
inline std::map<std::string,std::vector<unsigned char>> store;
inline unsigned free_entries=5000;
inline int nvs_get_stats(const char*,nvs_stats_t *s){s->free_entries=free_entries; return 0;}
inline int nvs_open(const char*,int,unsigned *h){*h=1;return 0;}
inline int nvs_commit(unsigned){return 0;}
inline int nvs_set_blob(unsigned,const char *k,const void *v,size_t n){
  auto p=static_cast<const unsigned char*>(v);
  store[k]={p,p+n};return 0;
}
inline int nvs_get_blob(unsigned,const char *k,void *v,size_t *n){
  if (!store.count(k) || store[k].size()!=*n) return 1;
  memcpy(v,store[k].data(),*n);return 0;
}
inline int nvs_set_u32(unsigned h,const char*k,uint32_t v){return nvs_set_blob(h,k,&v,sizeof(v));}
inline int nvs_get_u32(unsigned h,const char*k,uint32_t*v){size_t n=sizeof(*v);return nvs_get_blob(h,k,v,&n);}
