"""Simulate the M5Stick USB gesture choices and removal gates with PyYAML and a C++17 compiler."""
from pathlib import Path
import subprocess
import tempfile

import yaml


def read(name):
    return yaml.load((Path(__file__).resolve().parents[1] / "esphome" / name).read_text(),
                     Loader=yaml.BaseLoader)


def find(items, key):
    return next(item for item in items if item.get("id") == key)


m5, ble = read("m5stickc-plus.yaml"), read("ble-button.yaml")
power = find(m5["binary_sensor"], "external_power")
for key, default, script, flag, edge in [
    ("usb_connect_gesture", "Press", "usb_start_press", "usb_press_pending", "on_release"),
    ("usb_disconnect_gesture", "Double press", "usb_removal_press", "usb_removal_active", "on_press"),
]:
    option = find(m5["select"], key)
    assert option["options"] == ["Off", "Press", "Double press", "Long press"]
    assert option["initial_option"] == default and option["restore_value"] == "true"
    disable = option["on_value"][0]["if"]
    assert disable["condition"]["lambda"] == "return i == 0;"
    for cancel in (disable["then"], power[edge]):
        assert {"script.stop": script} in cancel
        assert {"lambda": f"id({flag}) = false;"} in cancel
        assert {"script.stop": "send_usb_gesture"} not in cancel

startup = find(m5["script"], "usb_start_press")["then"]
connect = next(action["lambda"] for action in startup if "id(send_usb_gesture)" in action.get("lambda", ""))
dispatch, done, finish = find(m5["script"], "send_usb_gesture")["then"]
shutdown, removal = [action["if"] for action in power["on_release"] if "if" in action]
assert shutdown["then"] == [{"script.execute": "battery_shutdown"}]
stop_wake, start = removal["then"]
assert stop_wake == {"script.stop": "motion_wake_press"}
assert start["script.execute"]["id"] == "usb_removal_press"
reserve, delay, wait, send, hold, release = find(m5["script"], "usb_removal_press")["then"]
assert reserve["lambda"] == "id(usb_removal_active) = true;"
assert delay["delay"] == "400ms"
assert send["lambda"].count("id(send_usb_gesture).execute(") == 1
assert release["lambda"] == "id(usb_removal_active) = false;"
for script in ("auto_press_once", "interval_tap"):
    assert "!id(usb_removal_active)" in find(ble["script"], script)["then"][0]["if"]["condition"]["lambda"]
for name, script in [("Double press", "press_double"), ("Long press", "press_long")]:
    assert {"script.execute": script} in next(b for b in ble["button"] if b["name"] == name)["on_press"]

# Compile the actual decision and dispatch lambdas with mock BLE, I2C and clock inputs.
source = r"""
#include <cassert>
#include <cstdint>
#include <optional>
#define id(x) x
#define ESP_LOGW(...) ((void)0)
#define ESP_LOGI(...) ((void)0)
namespace i2c { constexpr int ERROR_OK = 0; }
struct Script {
  bool busy = false;
  unsigned attempts = 0;
  bool is_running() const { return busy; }
  void execute() { busy = true; attempts++; }
} battery_shutdown, interval_tap, press_single, press_double, press_long;
struct Switch { bool state = false; } front_button;
struct Select {
  unsigned option;
  std::optional<unsigned> active_index() { return option; }
} usb_connect_gesture, usb_disconnect_gesture;
uint32_t usb_attempt_ms = 0;
struct Device {
  bool ready = false, fault = false;
  uint8_t power = 0;
  unsigned taps = 0;
  bool sending = false;
  void begin_usb_press() { taps++; sending = true; }
  void track_usb_gesture() { sending = true; }
  void finish_usb_press(bool) { sending = false; }
  bool usb_sending() const { return sending; }
  bool usb_ready(unsigned seconds) const { return seconds == 1 && ready && !sending; }
  int write_readv(int addr, const uint8_t *reg, int, uint8_t *out, int) {
    assert(addr == 0x34 && *reg == 0);
    *out = power;
    return fault;
  }
} device, *bus_i2c = &device, *bridge_link = &device;
bool usb_power_seen = false;
uint32_t now = UINT32_MAX - 2000, shutdown_at_ms = now + 5000;
uint32_t millis() { return now; }
struct Sender {
  void execute(int gesture) { """ + dispatch["lambda"] + """ }
  bool is_running() { return ![&]() { """ + done["wait_until"]["condition"]["lambda"] + """ }(); }
  void complete(int gesture) { """ + finish["lambda"] + """ }
} send_usb_gesture;
void startup() { """ + connect + """ }
bool arm() { """ + removal["condition"]["lambda"] + """ }
uint32_t limit() { """ + start["script.execute"]["deadline"] + """ }
bool proceed(uint32_t deadline) { """ + wait["wait_until"]["condition"]["lambda"] + """ }
void dispatch(uint32_t deadline) { """ + send["lambda"] + """ }
bool resume() { """ + hold["wait_until"]["condition"]["lambda"] + """ }
""" + r"""
int main() {
  usb_disconnect_gesture.option = 2;
  assert(!arm()); // cold battery boot
  usb_power_seen = true;
  assert(arm());
  usb_disconnect_gesture.option = 0;
  assert(!arm());
  usb_disconnect_gesture.option = 2;
  assert(limit() - now == 30000);
  battery_shutdown.busy = true;
  uint32_t deadline = limit();
  assert(deadline - now == 3500); // five-second shutdown across millis wrap
  now += 400;
  assert(!proceed(deadline)); // no Commander
  device.ready = true;
  press_long.busy = true;
  assert(!proceed(deadline));
  press_long.busy = false;
  front_button.state = true;
  assert(!proceed(deadline));
  front_button.state = false;
  assert(proceed(deadline));
  device.power = 0x20; dispatch(deadline); // replug between USB polls
  device.power = 0x80; dispatch(deadline);
  device.power = 0; device.fault = true; dispatch(deadline);
  assert(press_double.attempts == 0);
  device.fault = false;
  now = deadline - 1;
  dispatch(deadline);
  assert(press_double.attempts == 1 && !resume());
  press_double.busy = false;
  send_usb_gesture.complete(2);
  assert(!resume()); // no scheduled press before power-off
  battery_shutdown.busy = false;
  assert(resume());
  now = deadline;
  device.ready = false;
  assert(proceed(deadline));
  device.ready = true;
  dispatch(deadline); // reconnect too late
  assert(press_double.attempts == 1);

  // Different choices on the two edges must dispatch independently.
  for (unsigned in = 0; in < 4; ++in) {
    for (unsigned out = 0; out < 4; ++out) {
      usb_connect_gesture.option = in;
      usb_disconnect_gesture.option = out;
      for (unsigned edge = 0; edge < 2; ++edge) {
        const auto choice = edge ? out : in;
        device.taps = 0;
        press_double = {};
        press_long = {};
        if (edge) {
          if (arm()) dispatch(now + 3500);
        } else {
          startup();
        }
        assert(device.taps == (choice == 1));
        assert(press_double.attempts == (choice == 2));
        assert(press_long.attempts == (choice == 3));
        assert(device.sending == (choice != 0));
        assert(send_usb_gesture.is_running() == (choice >= 2));
        press_double.busy = press_long.busy = false;
        send_usb_gesture.complete(choice);
        if (choice == 1) device.finish_usb_press(true); // 150 ms release
        assert(resume());
      }
    }
  }
}
"""
with tempfile.TemporaryDirectory() as tmp:
    exe = Path(tmp) / "usb-removal"
    subprocess.run(["c++", "-std=c++17", "-x", "c++", "-", "-o", exe],
                   input=source, text=True, check=True)
    subprocess.run([exe], check=True)
print("USB removal guards and all 16 USB gesture combinations passed")
