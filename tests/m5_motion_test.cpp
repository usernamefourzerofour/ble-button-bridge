// Run from the repository root with g++ -std=c++17 tests/m5_motion_test.cpp -o /tmp/test-motion && /tmp/test-motion
#include "../esphome/components/button_ble_security/m5_motion.h"
#include <cassert>
#include <initializer_list>
#include <cstdio>

using bridge_motion::Monitor;

struct Bus {
  bool fail{false};
  uint8_t who{0x19};
  uint8_t registers[256]{};
  uint8_t mismatch{0};
  int write_readv(uint8_t, const uint8_t *reg, unsigned, uint8_t *out, unsigned) {
    if (fail) return 1;
    *out = *reg == 0x75 ? who : registers[*reg];
    if (*reg == mismatch) *out ^= 1;
    return 0;
  }
  int write(uint8_t addr, const uint8_t *data, unsigned len) {
    if (fail) return 1;
    assert(len == 2);
    if (addr == 0x68) registers[data[0]] = data[1];
    return 0;
  }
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
  assert(m.timeout_seconds() == 600);
  for (unsigned minutes : {1U, 120U, 10U}) {
    m.set_timeout_minutes(minutes);
    const uint32_t duration = minutes * 60000U;
    assert(!m.valid() && m.seconds_left(0) == minutes * 60);
    const uint32_t start = UINT32_MAX - 20000U;
    for (unsigned t=0; t<duration; t+=100) assert(!m.sample(start+t,still));
    m.set_timeout_minutes(minutes);  // Repeated value preserves the countdown.
    assert(m.seconds_left(start+duration-1)==1);
    assert(m.sample(start+duration,still));
  }
  m.set_timeout_minutes(1);
  assert(!m.sample(0,still));
  for (unsigned t=100; t<60000; t+=100) assert(!m.sample(t,still));
  assert(!m.sample(60000,bump) && m.seconds_left(60000)==60);
  m.set_timeout_minutes(0);
  m.set_timeout_minutes(121);
  assert(m.timeout_seconds()==60);
  Bus b;
  assert(m.configure(&b));
  assert(m.prepare(&b, 8));
  assert(b.registers[0x1F] == 0);
  for (uint8_t axis : {0x20, 0x21, 0x22}) {
    assert(b.registers[axis] == 8);
    Bus faulty;
    faulty.mismatch = axis;
    assert(!m.prepare(&faulty, 16));
    assert(faulty.registers[0x38] == 0);  // Do not arm with an unverified axis.
  }
  for (unsigned threshold : {1U, 8U, 16U, 32U, 64U}) {
    Bus sensor;
    assert(m.prepare(&sensor, threshold));
    for (uint8_t axis : {0x20, 0x21, 0x22}) assert(sensor.registers[axis] == threshold);
    assert(sensor.registers[0x38] == 0xE0);
  }
  for (unsigned invalid : {0U, 65U, 257U}) {
    Bus sensor;
    assert(!m.prepare(&sensor, invalid));
    assert(sensor.registers[0x38] == 0);
  }
  b.who=0;
  assert(!m.configure(&b));
  b.fail=true;
  assert(!m.prepare(&b, 8));
  m.sample(0,still);
  assert(!m.poll(&b,100) && !m.valid());
  puts("Stillness tests passed");
}
