"""Simulate the M5Stick USB removal gates with PyYAML and a C++17 compiler."""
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
option = find(m5["switch"], "double_on_usb_removal")
assert option["restore_mode"] == "RESTORE_DEFAULT_ON"
for cancel in (power["on_press"], option["turn_off_action"]):
    assert {"script.stop": "usb_removal_press"} in cancel
    assert {"lambda": "id(usb_removal_active) = false;"} in cancel
    assert {"script.stop": "press_double"} not in cancel

shutdown, removal = [action["if"] for action in power["on_release"] if "if" in action]
assert shutdown["then"] == [{"script.execute": "battery_shutdown"}]
stop_wake, start = removal["then"]
assert stop_wake == {"script.stop": "motion_wake_press"}
assert start["script.execute"]["id"] == "usb_removal_press"
reserve, delay, wait, send, hold, release = find(m5["script"], "usb_removal_press")["then"]
assert reserve["lambda"] == "id(usb_removal_active) = true;"
assert delay["delay"] == "400ms"
assert send["lambda"].count("id(press_double).execute()") == 1
assert release["lambda"] == "id(usb_removal_active) = false;"
for script in ("auto_press_once", "interval_tap"):
    assert "!id(usb_removal_active)" in find(ble["script"], script)["then"][0]["if"]["condition"]["lambda"]
assert {"script.execute": "press_double"} in next(b for b in ble["button"] if b["name"] == "Double press")["on_press"]

# Compile the actual decision and dispatch lambdas with mock BLE, I2C and clock inputs.
source = r"""
#include <cassert>
#include <cstdint>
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
struct Switch { bool state = false; } double_on_usb_removal, front_button;
struct Device {
  bool ready = false, fault = false;
  uint8_t power = 0;
  bool usb_ready(unsigned seconds) const { return seconds == 1 && ready; }
  int write_readv(int addr, const uint8_t *reg, int, uint8_t *out, int) {
    assert(addr == 0x34 && *reg == 0);
    *out = power;
    return fault;
  }
} device, *bus_i2c = &device, *bridge_link = &device;
bool usb_power_seen = false;
uint32_t now = UINT32_MAX - 2000, shutdown_at_ms = now + 5000;
uint32_t millis() { return now; }
bool arm() { """ + removal["condition"]["lambda"] + """ }
uint32_t limit() { """ + start["script.execute"]["deadline"] + """ }
bool proceed(uint32_t deadline) { """ + wait["wait_until"]["condition"]["lambda"] + """ }
void dispatch(uint32_t deadline) { """ + send["lambda"] + """ }
bool resume() { """ + hold["wait_until"]["condition"]["lambda"] + """ }
""" + r"""
int main() {
  double_on_usb_removal.state = true;
  assert(!arm()); // cold battery boot
  usb_power_seen = true;
  assert(arm());
  double_on_usb_removal.state = false;
  assert(!arm());
  assert(limit() - now == 30000);
  battery_shutdown.busy = true;
  uint32_t deadline = limit();
  assert(deadline - now == 4000); // five-second shutdown across millis wrap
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
  assert(!resume()); // no scheduled press before power-off
  battery_shutdown.busy = false;
  assert(resume());
  now = deadline;
  device.ready = false;
  assert(proceed(deadline));
  device.ready = true;
  dispatch(deadline); // reconnect too late
  assert(press_double.attempts == 1);
}
"""
with tempfile.TemporaryDirectory() as tmp:
    exe = Path(tmp) / "usb-removal"
    subprocess.run(["c++", "-std=c++17", "-x", "c++", "-", "-o", exe],
                   input=source, text=True, check=True)
    subprocess.run([exe], check=True)
print("USB removal guards and double press dispatch passed")
