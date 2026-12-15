#pragma once
#include <cmath>
#include <cstdint>

namespace bridge_motion {

// MPU6886 at +/-2 g. Compare each axis to a slow reference, independent of mounting angle.
class Monitor {
 public:
  void set_timeout_minutes(unsigned minutes) {
    if (minutes < 1 || minutes > 120 || minutes == timeout_minutes_) return;
    timeout_minutes_ = minutes;
    reset();  // A shorter setting must not put the device to sleep immediately.
  }
  unsigned timeout_seconds() const { return timeout_minutes_ * 60U; }
  void reset() { valid_ = false; }
  bool valid() const { return valid_; }
  unsigned seconds_left(uint32_t now) const {
    const uint32_t elapsed = now - last_motion_;
    const uint32_t duration = timeout_seconds() * 1000U;
    return !valid_ ? timeout_seconds() : elapsed >= duration ? 0 : (duration - elapsed + 999) / 1000;
  }
  bool sample(uint32_t now, const uint8_t *raw) {
    if (now - last_sample_ > 1000) reset();
    last_sample_ = now;
    float delta2 = 0, magnitude2 = 0;
    for (int i = 0; i < 3; ++i) {
      const float g = int16_t((uint16_t(raw[i*2]) << 8) | raw[i*2+1]) / 16384.0f;
      magnitude2 += g*g;
      if (!valid_) baseline_[i] = g;
      const float d = g - baseline_[i];
      delta2 += d*d;
      baseline_[i] += 0.05f*d;
    }
    // Zero/invalid data or very high acceleration cannot establish stillness.
    if (!(magnitude2 > 0.25f && magnitude2 < 2.25f)) {
      reset();
      return false;
    }
    if (!valid_ || delta2 >= 0.018f*0.018f) last_motion_ = now;
    valid_ = true;
    return seconds_left(now) == 0;
  }

  template<class Bus> bool configure(Bus *bus) {
    reset();
    uint8_t who = 0;
    // Keep INT open drain because the AXP192 shares GPIO35.
    return read(bus, 0x68, 0x75, &who, 1) && who == 0x19 &&
           put(bus, 0x68, 0x38, 0) && put(bus, 0x68, 0x37, 0xE0) &&
           put(bus, 0x68, 0x69, 0) && put(bus, 0x68, 0x6B, 0x01) &&
           put(bus, 0x68, 0x6C, 0x07) && put(bus, 0x68, 0x1C, 0) &&
           put(bus, 0x68, 0x1D, 0x04) && put(bus, 0x68, 0x19, 9);
  }
  template<class Bus> bool poll(Bus *bus, uint32_t now) {
    uint8_t raw[6];
    if (!read(bus, 0x68, 0x3B, raw, sizeof(raw))) {
      reset();
      return false;
    }
    return sample(now, raw);
  }
  template<class Bus> bool prepare(Bus *bus, unsigned threshold) {
    if (threshold < 1 || threshold > 64) return false;
    // AXP192 IRQ1: only ACIN/VBUS insert and remove. Clear old events first.
    if (!put(bus,0x34,0x40,0) || !put(bus,0x34,0x41,0) || !put(bus,0x34,0x42,0) ||
        !put(bus,0x34,0x43,0) || !put(bus,0x34,0x4A,0) ||
        !put(bus,0x34,0x44,0xFF) || !put(bus,0x34,0x40,0x6C)) return false;
    // DS-000193 rev 1.1 register map and sections 8.20-8.22 specify 0x20-0x22.
    // The setup summary in section 5.1 incorrectly starts at 0x1F.
    if (!put(bus,0x68,0x1D,1)) return false;
    for (uint8_t reg = 0x20; reg <= 0x22; ++reg) {
      uint8_t actual = 0;
      if (!put(bus,0x68,reg,threshold) || !read(bus,0x68,reg,&actual,1) || actual != threshold)
        return false;
    }
    // Latched active-low motion interrupt, 25 Hz, all axes.
    return put(bus,0x68,0x69,0xC0) &&
           put(bus,0x68,0x19,39) && put(bus,0x68,0x38,0xE0) && put(bus,0x68,0x6B,0x21);
  }
  template<class Bus> bool clear_motion_irq(Bus *bus) {
    uint8_t status;
    return read(bus,0x68,0x3A,&status,1);
  }
 private:
  template<class Bus> static bool read(Bus *bus, uint8_t addr, uint8_t reg, uint8_t *out, unsigned n) {
    return bus->write_readv(addr,&reg,1,out,n) == 0;
  }
  template<class Bus> static bool put(Bus *bus, uint8_t addr, uint8_t reg, uint8_t value) {
    const uint8_t data[] = {reg,value};
    return bus->write(addr,data,2) == 0;
  }
  float baseline_[3]{};
  unsigned timeout_minutes_{10};
  uint32_t last_motion_{0}, last_sample_{0};
  bool valid_{false};
};
}  // namespace bridge_motion
