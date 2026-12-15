// Run from the repository root with g++ -std=c++17 tests/m5_motion_test.cpp -o /tmp/test-motion && /tmp/test-motion
#include "../esphome/components/button_ble_security/m5_motion.h"
#include <cassert>
#include <initializer_list>
#include <cstdio>

using bridge_motion::Monitor;

struct Bus {
  bool fail{false};
  uint8_t who{0x19};
  int write_readv(uint8_t, const uint8_t *reg, unsigned, uint8_t *out, unsigned) {
    if (fail) return 1;
    if (*reg == 0x75) *out = who;
    return 0;
  }
  int write(uint8_t, const uint8_t *, unsigned) { return fail ? 1 : 0; }
};

int main() {
  const uint8_t still[] = {0,0,0,0,0x40,0};   // 1 g along Z
  const uint8_t noise[] = {0,40,0,0,0x40,0};
  const uint8_t bump[] = {2,0,0,0,0x40,0};
  const uint8_t side[] = {0xC0,0,0,0,0,0};   // -1 g along X
  const uint8_t bad[6]{};
  for (uint32_t start : {0U, UINT32_MAX-100000U}) {
    Monitor m;
    for (unsigned t=0; t<600000; t+=100)
      assert(!m.sample(start+t, t%200 ? still : noise));
    assert(m.seconds_left(start+599999)==1);
    assert(m.sample(start+600000,still));
    m.reset();
    for (unsigned t=0; t<600000; t+=100) assert(!m.sample(start+t,still));
    assert(!m.sample(start+600000,bump));
    assert(m.seconds_left(start+600000)==600);
    assert(!m.sample(start+600100,bad) && !m.valid());
    for (unsigned t=0; t<600000; t+=100) assert(!m.sample(start+600200+t,side));
    assert(!m.sample(start+1202000,side));  // missed samples
    assert(m.seconds_left(start+1202000)==600);
  }
  Monitor m;
  Bus b;
  assert(m.configure(&b));
  b.who=0;
  assert(!m.configure(&b));
  b.fail=true;
  assert(!m.prepare(&b));
  m.sample(0,still);
  assert(!m.poll(&b,100) && !m.valid());
  puts("Stillness tests passed");
}
