"""Run with python3 tests/usb_press_test.py and a C++17 compiler. No radio required."""
from pathlib import Path
import subprocess
import tempfile

root = Path(__file__).resolve().parents[1]
header = (root / "esphome/components/button_ble_security/button_ble_security.h").read_text()
package = (root / "esphome/m5stickc-plus.yaml").read_text()
startup = package.split("  - id: usb_start_press\n")[1].split("  - id: screen_backlight")[0]
assert startup.count("id(send_usb_gesture).execute(id(usb_connect_gesture).active_index().value_or(0))") == 1
assert package.count("->begin_usb_press()") == 1
assert "script.execute: press_single" not in startup
assert "->usb_ready(" in startup
assert header.count("this->finish_usb_press(false);") == 2  # disconnect and unsubscribe


def section(start, end):
    return header[header.index(start):header.index(end, header.index(start))]


source = r"""
#include <cassert>
#include <cstdint>
#include <functional>
#include <vector>
#define ESP_LOGI(...) ((void)0)
struct Mock {
  uint32_t now = 0, release_at = 0;
  bool subscribed_ = false, front_button_down_ = false, test_ = false, pending_init_ = false;
  std::function<void()> pending;
  uint32_t millis() const { return now; }
  void set_timeout(const char *, unsigned delay, std::function<void()> fn) {
    release_at = now + delay;
    pending = fn;
  }
  void cancel_timeout(const char *) { pending = nullptr; }
  struct Radio {
    std::vector<uint8_t> value, packets;
    void set_value(std::vector<uint8_t> bytes) { value = bytes; }
    void notify() {
      assert(value.size() == 1);
      packets.push_back(value.front());
    }
  } radio, *notify_ = &radio;
""" + section("  bool idle_for_press()", "  // Send one gesture") + section(
    "  void arm_usb_press()", "  // Order matches"
) + section("  uint32_t usb_quiet_since_", "  struct Trial") + r"""
};
int main() {
  Mock manual, boot;
  manual.subscribed_ = true;
  manual.set_front_button(true);
  manual.set_front_button(false);
  assert((manual.radio.packets == std::vector<uint8_t>{1,0}));

  boot.arm_usb_press();
  boot.now = 25000;
  assert(!boot.usb_ready(10));
  boot.subscribed_ = true;
  boot.usb_quiet_since_ = boot.now;
  boot.now += 9999;
  assert(!boot.usb_ready(10));
  boot.now++;
  assert(boot.usb_ready(10));
  boot.begin_usb_press();
  assert(boot.release_at == boot.now + 150);
  boot.set_front_button(false);  // no competing release
  assert(boot.radio.packets.size() == 1 && boot.usb_sending());
  boot.now = boot.release_at;
  boot.pending();
  assert(boot.usb_sent() && boot.idle_for_press());
  assert(boot.radio.packets == manual.radio.packets);

  boot.now = UINT32_MAX - 1000;
  boot.arm_usb_press();
  boot.now += 10000;
  assert(boot.usb_ready(10));
  boot.begin_usb_press();
  boot.finish_usb_press(false);
  assert(!boot.pending && !boot.usb_sent() && !boot.usb_sending());
  assert(boot.radio.packets.size() == 3);

  // The multi-packet scripts own the sender until their last packet or a disconnect.
  boot.front_button_down_ = false;  // The GATT disconnect handler clears this after cancelling the tap.
  boot.track_usb_gesture();
  assert(boot.usb_sending() && !boot.usb_ready(0));
  boot.set_front_button(true);
  assert(boot.radio.packets.size() == 3);
  boot.finish_usb_press(true);
  assert(boot.usb_sent() && boot.usb_ready(0));
  boot.track_usb_gesture();
  boot.finish_usb_press(false);
  boot.finish_usb_press(true); // script cleanup must not overwrite an interruption
  assert(!boot.usb_sending() && !boot.usb_sent());
}
"""
with tempfile.TemporaryDirectory() as tmp:
    exe = Path(tmp) / "usb-test"
    subprocess.run(["c++", "-std=c++17", "-x", "c++", "-", "-o", exe],
                   input=source, text=True, check=True)
    subprocess.run([exe], check=True)
print("Simulated front button and USB startup tests passed")
