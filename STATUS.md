# Project status

Updated 2026-12-22. Active hardware is the M5StickC Plus with ESPHome 2026.11.0 and Commander. The installation guide covers the M5StickC Plus YAML in Home Assistant’s ESPHome Device Builder. The bridge uses the native ESPHome API.

## Remove vibration diagnostics (0.1.35)

The M5StickC Plus no longer records, stores or transfers vibration samples. The nine related Home Assistant entities and the offline viewer have been removed. The MPU6886 still handles stationary sleep and motion wake. The firmware does not erase existing records on the device or in Home Assistant.

ESPHome 2026.11.3 validated the example with a local Git mirror. Comparing generated code against 0.1.34 confirmed the other entity keys are unchanged. USB startup, all 16 USB gesture combinations and stillness tests passed on the host. Physical verification is pending.

## Selectable USB gestures (0.1.34)

The M5StickC Plus now has independent **USB connect gesture** and **USB disconnect gesture** selectors. Defaults are **Press** and **Double press** respectively. Both support **Off**, **Press**, **Double press** and **Long press**. A saved disabled switch from an earlier version maps to **Off** unless a selection already exists.

ESPHome 2026.11.3 validated and compiled the example using a local Git mirror. Host tests exercised all 16 gesture pairs, cancellation guards, the single tap, timing, motion and vibration. A separate simulation checked migration against the previous entity keys and saved selections. Hardware checks for persistence and execution on each USB event are pending.

## Double press on USB removal (0.1.33)

On 2026-12-22 the owner confirmed that the regular **Double press** and **Long press** buttons in Home Assistant both worked with the Commander. The installed bridge and ESPHome versions were not reported. This result applies to the Home Assistant buttons. Physical double and long presses still need verification.

Firmware **0.1.33** calls the same Double press script on confirmed USB removal. The new saved switch defaults to on. ESPHome 2026.11.3 validated and compiled the M5StickC Plus example using a local Git mirror. Host tests passed for unplug handling, startup, motion and vibration. The unplug action still needs a vehicle test.

## Auto press every 5 minutes (0.1.32)

Owner request (2026-12-20) after regen reverted to 100% while driving: the assigned action sets a fixed 50% level, so more frequent presses are safe. Firmware **0.1.32** changes the Auto press interval default from 1800 to 300 seconds and applies 300 once on upgrade with a new migration flag, as 0.1.16 did for 1800. Later edits in HA are kept across restarts. Validated with `esphome config` only.

## Motion wake press (0.1.31)

The owner asked for a button press when motion wakes the device. Firmware **0.1.31** adds **Motion wake press** under Configuration (Off, Press, Double press, Long press; default Press, saved on the device). At boot after deep sleep it counts as a motion wake when GPIO35 woke the device, the MPU6886 shows a motion flag and the AXP192 reports no USB insertion. It waits up to 120 s for the Commander to subscribe, 2 s more, then sends Press through the 200 ms front-button tap used by the scheduled press, or the experimental double and long scripts. Validated with `esphome config` on ESPHome 2026.11.0; the existing USB press host test still passes. Not compiled or tested on hardware.

## Interval press (0.1.30)

The owner reported a missed 30-minute action while the connection indicator was green. The physical button worked. The installed version and ESPHome build for that drive are unknown. No live trace was available. The scheduled Press now uses the front button path for 200 ms. The Commander connection LED switch defaults to off and restores the saved selection. The display indicator stays independent. Hardware verification is pending.

## Experimental vibration logger (removed in 0.1.35)

Firmware **0.1.29** adds opt-in USB-powered MPU6886 vibration logging, a bounded local store, ESPHome text sensor transfer and an offline HTML viewer. ESPHome 2026.11.3 compiled the package using a local Git mirror. Host tests covered known-frequency data, storage, queue rollover, reconnect and replay. A browser test decoded the synthetic HA-style CSV and exported summary and XYZ data. Existing motion and USB press tests passed. Real FIFO timing, available NVS space, Recorder retention, BLE coexistence and use in the car remain unverified.

## X-axis wake under investigation

The owner's ESPHome 2026.11.3 log following the 0.1.27 update shows sleep after ten minutes, followed by a rapid restart. The wake report identified GPIO35, no USB event and an X-axis motion flag. The report alone cannot distinguish a physical vibration from a sensor transient.

Firmware **0.1.28** adds a saved wake threshold. The first trial uses 16 instead of 8 on all axes. Host tests verified register values and rejected out-of-range settings. Real-world wake sensitivity needs testing.

## Immediate wake under investigation

The owner reported no movement, button press or USB change. The latest ESPHome 2026.11.3 log following the 0.1.26 update shows the sleep checks passed, ESPHome began sleep, the API disconnected and a new boot followed almost immediately. No wake cause was visible over Wi-Fi.

Firmware **0.1.27** publishes Last wake reason after boot. Host simulations covered motion, button B, power events, missing sensor data, software restart and brownout. No change to motion sensitivity. Confirm wake sources on hardware.

## Motion interrupt before sleep

The owner's ESPHome 2026.11.3 log showed a ten-minute countdown and a new motion interrupt 619 ms after preparation started. The log did not identify an axis. The 0.1.25 wake configuration wrote 0x1F through 0x21, leaving the Z threshold at 0x22 unconfigured according to the MPU6886 register map.

Firmware **0.1.26** writes and verifies the X, Y and Z thresholds and reports individual motion flags if sleep is cancelled. Host tests passed for the three register addresses, simulated readback mismatches and the existing USB startup gesture. Physical sleep and wake still need verification.

## Sleep transition under test

The owner's 2026-12-15 log from ESPHome 2026.11.3 shows preparation followed by cancellation 231 ms later and a fresh 600-second countdown. This was the earlier build without the configurable delay. The exact failed check is unknown.

Firmware **0.1.25** performs the last baseline comparison before switching accelerometer modes, then checks for a fresh motion interrupt and logs cancellation reasons. ESPHome 2026.11.3 compiled the package. Host checks covered the final gate, motion countdown and USB tap. Actual sleep and wake still need hardware verification.

## Adjustable stillness delay

Firmware **0.1.24** exposes **Stillness sleep delay** in minutes with a default of 10. ESPHome 2026.11.3 validated the example and generated C++ code. Host tests passed for 1, 10 and 120 minutes, motion resets, clock wrap and the existing USB tap. Verify persistence on hardware.

The owner's Home Assistant history showed 18 consecutive ten-minute countdown resets with continuous updates. The transition to sleep remains under investigation. This setting changes the delay only.

## USB startup press confirmed

On 2026-12-15 the owner confirmed that the USB startup press worked on the M5StickC Plus after the 0.1.23 change to a 150 ms front button tap. The installed ESPHome version was not reported.

Firmware **0.1.23** changes only the USB startup gesture to the front button path. The owner reported that the updated device still missed startup while the physical front button worked immediately. The owner saw TX DONE after the countdown on 0.1.22. The local four-packet script finished, but the car did not respond. No BLE trace confirms delivery. ESPHome 2026.11.3 compiled this build. A mock radio test (`python3 tests/usb_press_test.py`) matched the front button notifications and checked the scheduled release, interrupted send and wait gate.

## Earlier builds

Firmware **0.1.22** runs ESPHome safe shutdown hooks before the AXP192 power cut. The owner saw 0.1.21 and LINK after flashing, then 0.1.17 after a power cycle. Early OTA rollback is likely, pending logs and a hardware retest. ESPHome 2026.11.3 compiled this build. A host test with a simulated power chip checked hook ordering, USB return, disabled shutdown and I²C errors. Actual bootloader behavior remains untested.

Firmware **0.1.21** carries forward the 0.1.20 USB startup changes and uses LINK on the display. The firmware keeps the BLE identity, UUIDs and button settings. The Linux add-on uses new MQTT identifiers.

Firmware **0.1.20** addresses another missed USB startup press. The owner saw no TX message. The owner later confirmed 0.1.17 on the device after a USB power cycle. That version had no TX indicator. The original cause is unknown. The first valid powered sample arms the regular Press script directly. ESPHome 2026.11.3 compiled the package. Host checks covered delayed connection, late initialization, interruption, clock rollover and the shared script path. Vehicle response remains unverified.

Firmware **0.1.19** adds M5StickC Plus stillness sleep. ESPHome 2026.11.3 compiled the example. The host test covers synthetic acceleration, sensor errors, missed samples and clock wrap. The threshold, physical wake sources, power consumption, USB transitions and BLE reconnect after sleep need testing on the device.

Firmware **0.1.18** investigates a missed boot press reported by the owner on 2026-12-15. The installed firmware and ESPHome versions were not confirmed. No log establishes whether the press was queued, transmitted or acted upon. The M5StickC Plus example compiled with ESPHome 2026.11.3. A host test covered late initialization, the three-second gate, interrupted sends, TX errors, timer wrap and the existing diagnostic sequences. Vehicle verification remains open.

Firmware **0.1.17** disables both network reboot timers and automatic fallback hotspot startup. ESPHome 2026.11.3 compiled the M5StickC Plus example. Offline operation in the vehicle still needs verification.

Firmware **0.1.16** sets the Auto press interval to 1800 seconds on first launch, including upgrades with a saved value. Later changes are restored normally.

Firmware **0.1.15** restores Auto press and adds Press on USB power (M5StickC Plus, default on). ESPHome 2026.11.3 compiled the example successfully. A host simulation of the YAML actions checked both switch combinations (all four states), late subscription, reconnect, cancellation and manual enable. Physical power cycling and vehicle response remain unverified.

Firmware **0.1.14** arms battery shutdown on the first valid USB reading and updates the M5StickC Plus display. The owner saw USB unplugged in HA and reported the power-off countdown after reconnecting and removing USB again (running firmware and ESPHome versions unspecified). ESPHome 2026.11.3 config and full build passed with the example board settings. Generated code enables initial state triggers for USB. Display preview is a host simulation. First unplug and physical display remain to be verified.

Firmware **0.1.13** fixes auto press, which never pressed in 0.1.7–0.1.12. Owner video on 0.1.12 showed **Next press in 0 s** standing still with Auto press on. Code inspection: ESPHome's optimistic template switch runs `turn_on_action` before it publishes the new state, so the `while: switch.is_on` loop ended immediately. The loop now runs until `turn_off_action` stops it.

Firmware **0.1.12** adds display countdowns for the battery power-off and the next auto press on top of Codex's 0.1.11 gesture trials. Validated with `esphome config` only.

Firmware **0.1.11** adds [manual gesture tests](esphome/README.md#gesture-tests-0111). The owner confirms single press works. The firmware revision for that observation is unspecified. ESPHome 2026.11.3 config and source generation passed locally. A host simulation checked all 11 sequences at four requested delays. No vehicle results for the diagnostic controls yet.

Firmware **0.1.10**: owner report on 0.1.9, the device did not power itself off after USB was removed. It is not yet known whether the **USB power** sensor changed. 0.1.10 counts ACIN or VBUS as USB power and logs the raw AXP192 status register on every change, so the next unplug test shows which input the USB-C port feeds. Log evidence from the owner (0.1.10, ESPHome 2026.11.3, 2026-12-14 19:39–19:40): after unplugging, the AXP192 status read 0x01 (ACIN and VBUS both absent), **USB power** went off, the 10 s countdown started and `Powering off (no USB power)` was logged, followed by an API disconnect. The API reconnected afterwards. Owner report: the device stayed off and started again when USB was plugged back in, so power-off on battery works on 0.1.10. The status value with USB connected was not in the log.

Firmware **0.1.9** adds power-off on battery for the M5StickC Plus (USB power sensor, switch and delay). Owner report 2026-12-14: 0.1.9 (commit dcdad82) built with ESPHome 2026.11.3 in Device Builder, flashed over the air, and the display shows v0.1.9. The 0.1.7–0.1.9 features (auto press, screen timeout, power-off on battery) and the 0.1.6 gestures are not yet tested on hardware. Which AXP192 input the USB-C port feeds (ACIN assumed) is unverified on hardware. Firmware **0.1.8** adds a screen idle timeout on the M5StickC Plus (backlight off, side button B wakes it). Validated with `esphome config` only. Firmware **0.1.7** adds an interval auto-press (switch, interval number and gesture select) on top of 0.1.6. Its press sequences are unchanged from 0.1.6. Validated with `esphome config` only. The C++ compile and hardware run are pending.

Firmware **0.1.6** replaces the untested 0.1.5 double-press candidate and adds a long-press candidate. Both end with `00`, like the HA single press that works. The physical button, HA single press and the automatic pairing flow still follow the 0.1.4 behavior. Hardware results below are from 0.1.4. 0.1.5 was not tested on hardware. The 0.1.6 build and vehicle response are pending.

## Verified on hardware

- The M5Stick display showed bridge firmware **0.1.4**, from the automatic-pairing change (`2dc5f0d`). The device uses [the M5StickC Plus package](esphome/m5stickc-plus.yaml).
- Pairing recovered after a restart. Earlier attempts connected at BLE level, logged an LTK negative reply, then timed out after about 30 s with authentication reason `0x63`. At 15:32:35 authentication succeeded, notifications were enabled, and the firmware answered Commander's `B6` initialization request. Reconnects at 15:34 and 15:43 also authenticated and enabled notifications. The previous key state on each device was not established.
- The owner reported that Home Assistant single press can execute the assigned action. A controlled test with the known-working action assigned only to double press did not execute it. The device logged `Sending double press` at 15:47:07.447 and 15:47:57.932 while Commander notifications were enabled. These log lines precede the notify call. They show script execution and an attempted send, with delivery and interpretation by Commander still unverified.
- The front button logged both physical press/release pairs at 15:47:50.028–15:47:50.436, with 199 ms from the first release to the second press. The current physical button path sends only `01` and `00`. A double-click action still did not execute. Long press has also been reported as failing, but this log does not establish the result of a controlled HA long-press test.

Evidence is the owner-provided ESPHome log from 2026-11-22, lines 167–176, 188–189, 224–229, 250 and 264–279, plus the owner's reported app and vehicle observations. The attachment stays outside the repo because it contains local network identifiers. Hardware observations are distinct from code review and earlier simulated timing checks.

## Earlier gesture diagnosis (0.1.4)

The failed 0.1.4 HA double-press test bypasses the physical click detector. In [the ESPHome scripts](esphome/ble-button.yaml), HA single sends `01 → 00 → C1 01 → 00`, whereas 0.1.4 HA double sends `C1 02` by itself and HA long sends `C3 01` by itself. These sequences come from the [reference implementation](https://github.com/Beat-YT/s3xy-virtual-button). Compatibility of the standalone double and long notifications with this Commander setup remains unverified. The app's press animation shows a press indication, with gesture classification and action execution still separate.

See [TODO.md](TODO.md) for the next test and [DECISIONS.md](DECISIONS.md) for prior changes and recovery notes.
