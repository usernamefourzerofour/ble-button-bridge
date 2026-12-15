# BLE Button Bridge on an ESP32 (ESPHome)

An alternative to the Home Assistant add-on: an ESP32 placed close to the car pretends to be the
Enhance Auto `ENH_BTN` button. It talks to Home Assistant through the native ESPHome API, so
neither MQTT nor the add-on is needed.

Use this when the Home Assistant machine is too far from the car. The Commander sits inside the
car, and a real button is only centimetres away from it, so the signal must be strong.

## Upgrading existing installations

The M5StickC Plus package path is unchanged. For the generic package use `esphome/ble-button.yaml`. Keep your existing device name and API key for OTA. Change the local friendly name to BLE Button Bridge if desired. If you have a custom 10-byte button ID, copy its exact value into `bridge_button_id` before updating. The advertised BLE name and default button ID are unchanged.

## What you need
- An ESP32 with Bluetooth: original ESP32, ESP32-S3 or ESP32-C3. **Not** ESP32-S2.
- A USB power supply near the car (carport, garage, a window facing the driveway).
- The **ESPHome Device Builder** add-on in Home Assistant, or the `esphome` command line tool (2026.11 or newer).

## Install
1. In ESPHome Device Builder, create a device for your board and select the ESP-IDF framework.
2. Keep the generated Wi-Fi, API and OTA settings and add this package:

   ```yaml
   packages:
     bridge: github://usernamefourzerofour/ble-button-bridge/esphome/ble-button.yaml@main
   ```

3. Install it. The first time over USB, after that over Wi-Fi.
4. Home Assistant discovers the device. Add it under *Settings → Devices & services*.

## M5StickC Plus
For an existing device, replace only the bridge entry in `packages`. Keep your current ESPHome name, API, OTA, Wi-Fi and any other packages. If you customized the button ID, use `bridge_button_id` for the same value.

```yaml
packages:
  bridge:
    url: https://github.com/usernamefourzerofour/ble-button-bridge
    ref: main
    files: [esphome/m5stickc-plus.yaml]
    refresh: always
```

The short GitHub package syntax can reuse a cached copy for a day. `refresh: always` checks for updates at build time. Install the new build on the device. Restarting alone keeps the installed firmware. See [the complete example](example-m5stickc-plus.yaml).

With 0.1.21 look for LINK in the header and the USB press delay setting in Home Assistant. The large NEXT PRESS IN timer belongs to Auto press. The USB countdown appears at bottom right. Version 0.1.17 had no TX indicator.

Extras:
- The red LED lights up while the Commander is connected.
- When the Commander is ready, the front M5 button sends button-down (`01`) and button-up (`00`) as they happen, so the Commander sees the actual timing. The Home Assistant buttons still send their individual single, double and long press commands.
- The screen turns on at power-up and shows Commander readiness, charging status, estimated battery percentage and the bridge firmware version.
  The display's power and backlight come from the AXP192 power chip, which is switched on over I2C at boot.

ESPHome warns about GPIO10 (flash) and GPIO5/GPIO15 (strapping pins). On the M5StickC Plus these are
the LED and the display, so the warnings can be ignored. Keep it on USB power; the 120 mAh battery only lasts a few hours.

## Driving without Wi-Fi

Starting with 0.1.17, losing Wi-Fi or the Home Assistant API does not reboot the device. Bluetooth and Auto press run locally. The package creates no hotspot and disables automatic startup of an ordinary fallback AP in the device YAML. Keep the home network credentials for reconnecting and OTA updates. Avoid local nonzero `reboot_timeout` overrides or an always-on AP. If the saved credentials become invalid, USB may be required to update them.

## Pairing
1. Open the device's logs in ESPHome Device Builder.
2. Sit in the car (awake) and open **Buttons → Add Button** in the companion app. The M5StickC Plus
   advertises automatically, so you can leave the front button alone. A bonded Commander can reconnect automatically.
3. The log should show `Commander connected` and `Requested BLE encryption`. Look for
   `Commander notifications enabled`, `ID write: B6` and `Sent Commander initialization reply`.

## Entities
- **Press**, **Double press**, **Long press** (buttons)
- **Commander connected** (binary sensor)
- **Auto press** remembers its state across power cycles (initially off). Manual enable presses immediately. After a restart the first regular press waits one interval. Offline intervals are skipped.
- **Press on USB power** (M5StickC Plus, Configuration, initially on) sends one **single** press when USB is connected and the Commander is subscribed. This includes a restart or OTA update with USB attached. A BLE reconnect alone does not trigger it. Unplug or disable the option to cancel a pending press. When both switches are on, the next automatic gesture follows one full interval after this single press. Both switches are saved locally.
- **Auto press interval** (number, seconds, 5–86400, default 1800) and **Auto press gesture** (select: Press, Double press, Long press). The first boot with 0.1.16 sets the interval to 1800 seconds (30 minutes), replacing any previous interval. Both settings are then kept across restarts. Use Press until double and long press are confirmed on hardware.

For schedules more complex than a fixed interval, use a Home Assistant automation that presses the **Press** button instead.

## If you also run the add-on
Stop the add-on (or remove the button from the Commander first). Both advertise as `ENH_BTN`.

## USB startup press diagnostics

**USB press delay** is saved locally, defaults to 10 seconds and accepts 1–90 seconds. The delay starts again on a new subscription or initialization reply. The bridge waits for a free sender and runs the same **Press** script as the manual button once.

Watch the bottom right corner or **USB press status** in HA. TX WAIT means waiting for a subscription. TX 10s counts down. TX BUSY means another action is active. TX DONE means the script completed, without confirmation from the car. TX FAIL means interruption. TX OFF indicates a disabled switch. NO USB indicates battery power. RESUME indicates a wake without new USB power.

## Sleep when stationary (M5StickC Plus)

**Sleep when stationary** is on by default and saved locally. Ten minutes of quiet MPU6886 readings put the ESP32 into deep sleep even with USB power. The device stops sending presses and disconnects from Wi-Fi and BLE. The power controller and motion sensor stay powered. The shorter battery shutdown timer still takes priority when USB is removed.

At 10 Hz, an acceleration change of at least 0.018 g relative to a slow three-axis average resets the timer. Missing or invalid data cannot count as stillness. Check **Stillness sleep remaining** in HA or the amber **Z m:ss** on the active screen. This detects motion of the device, not vehicle speed or Park. Smooth travel or vibration can cause false results. Disable the switch for bench testing or uninterrupted stationary use.

Wake by moving the unit or pressing side button B. A motion or button wake with uninterrupted USB power should not send a new USB press. Auto press resumes from a fresh interval if enabled. A true USB insertion still uses the saved startup option. Wake the device before an OTA update.

## M5StickC Plus screen
The screen turns off after **Screen timeout** seconds (number, default 30, 0 = always on). Only the backlight turns off; BLE, Wi-Fi, HA and auto press keep running. The side button (B, G39) wakes it without sending anything to the Commander. The front button and a Commander connect or disconnect also wake it, and the front button still sends its press. The **Screen** switch shows the state and can turn it on or off from HA.

## M5StickC Plus power-off on battery
**Power off on battery** (switch, on by default) turns the device off when USB power has been gone for **Battery shutdown delay** seconds (default 30). If USB returns within the delay, nothing happens. Plugging USB back in turns it on again. The feature only acts after the **USB power** sensor has been on at least once since boot, so a device started on battery with the power button stays on until USB is connected and removed. The **USB power** sensor reads AXP192 register 0x00 bit 7 (ACIN) or bit 5 (VBUS), and the log shows the raw value on every change. Check that it follows the cable before relying on the feature.

## Gesture tests (0.1.11)

Park the car, disable **Auto press**, and wait for Commander ready. Use distinct, harmless actions for single, double and long. First confirm that **Press** works. Choose **Test sequence**, leave **Packet delay** at 10 ms and tap **Send test** once. Wait for the result before the next test. Selecting a sequence never sends a press.

| Test | Notifications in order |
| --- | --- |
| S1 | `01 → 00 → C1 01 → 00` |
| S2 | `01 → 00` |
| S3 | `C1 01` |
| D1 | `C1 02` |
| D2 | `C1 02 → 00` |
| D3 | `01 → 00 → C1 02 → 00` |
| D4 | `01 → 00 → 01 → 00` |
| L1 | `C3 01` |
| L2 | `C3 01 → 00` |
| L3 | `01 → 00 → C3 01 → 00` |
| L4 | `01 → 00` (fixed 1500 ms hold) |

Start with S1–S3. Compare S1, D3 and L3 at the same delay. Try D4 again at 150 ms. Packet delay sets each requested gap (5–2000 ms) except L4. It has no effect on a single notification. The ESPHome scheduler and BLE connection can affect actual timing. Each TX line shows the test ID, bytes, local result and milliseconds since boot. Record which action ran and how many times. ESP_OK only confirms local acceptance. A disconnect or notification unsubscribe cancels pending packets.

## M5StickC Plus display

![Simulated M5StickC Plus screens](display-preview.png)

Simulated at 240 × 135 and enlarged. The bolt indicates charging. USB and BAT identify the power source. CMD, Wi-Fi and HA show Commander readiness, network and API connectivity. Amber CMD indicates linking. The blue ring counts down to the next auto press. Red takes priority during shutdown. Plug USB back in to cancel it. A USB-powered boot now arms shutdown on the first reading.
