# Decisions and lessons

## 2026-11-22. Restore automatic pairing

0.1.4 (`2dc5f0d`) disables hold-to-pair in the M5StickC Plus package. A prior hold-to-pair build failed to pair after the owner removed the button in the app. In 0.1.4 the M5Stick advertises automatically and can remove the stored bond when it receives `A1`. App removal alone does not establish that `A1` reached the device. A later restart restored pairing. If the authentication timeout returns, collect the first attempt after restarting both devices before changing firmware or clearing bonds. An [Espressif report](https://github.com/espressif/esp-idf/issues/19286) describes a similar log pattern. [ESPHome 2026.11.0](https://esphome.io/changelog/2026.11.0/) already contains a workaround for that reported issue, so the pattern alone does not identify the cause here.

For a M5StickC Plus power cycle, unplug USB, hold the side power button for about 6 s to turn off, then about 2 s to turn on. A brief press did not restart the owner's device. [M5Stack hardware README](https://github.com/m5stack/M5StickC-Plus#readme)

## 2026-11-22. Test the BLE gesture before retuning the switch

Local gesture classification (`4aa8f75`) was simulated but did not establish Commander compatibility. A later change (`d0c8425`) moved the physical button to raw down/up events. The failed HA double-press test bypasses both approaches. Verify the BLE sequence before changing physical click timing again.

## 2026-11-22. Verify the build and both Git references

The ESPHome package and its external BLE component each have a Git reference. A package-only rollback can still use the current BLE code. Pin both for a controlled rollback. When building from `main`, account for the package cache. The full package syntax supports `refresh: always`. Check the LINK version on the display after flashing. [ESPHome package documentation](https://esphome.io/components/packages/#remotegit-packages)

The HA repair for `ESPHome Web acf300` referred to the old registration. The new `ble-button` uses the current API key from its own YAML. Device Builder's Online badge confirms reachability. The LINK pairing path uses BLE independently of HA. [Home Assistant integration documentation](https://www.home-assistant.io/integrations/esphome/)

## 2026-11-22. Instrument the HA double-press experiment

Firmware 0.1.5 tests two down/up pairs followed by `C1 02` through the existing HA Double press entity. The candidate timings are fixed for the trial. The test uses the same GATT notification operation as ESPHome and logs the return status for each packet. `ESP_OK` means the local stack accepted that call. The vehicle action is the acceptance check. The physical button path stays as the baseline pending the test.

## 2026-11-25. End the gesture candidates with `00`

Firmware 0.1.6 supersedes the 0.1.5 double-press trial before it reached hardware. The only sequence known to work, HA single press, ends with `00` after the gesture packet `C1 01`. The 0.1.4 standalone `C1 02` failed, and the 0.1.5 candidate also lacked the closing `00`. 0.1.6 appends `00` to the double-press candidate and gives long press the same shape: down, a 1 s hold, `C3 01`, `00`. Both reuse the 0.1.5 per-packet TX logging, now named `send_gesture_packet()`. The reference repository's README says double and long press work, but its sketch sends them as single packets and its issues do not discuss them.

## 2026-12-14. Interval auto-press on the device

The owner asked for the ESPHome device to press the button at a given interval. Firmware 0.1.7 adds an **Auto press** switch, an **Auto press interval** number (seconds) and an **Auto press gesture** select. The loop runs on the device, so it keeps its timing when the HA connection drops. It reuses the existing press scripts and their `ready_for_press()` guard. The switch uses `ALWAYS_OFF`, so a power cycle in the car never starts presses by itself. The interval and gesture survive restarts. The gesture defaults to Press, the only sequence confirmed on hardware.

## 2026-12-14. Screen idle timeout

The owner asked for the screen to turn off when idle and wake again while the device keeps running. Firmware 0.1.8 switches only the AXP192 LDO2 backlight and skips drawing while it is off. The display controller (LDO3) stays powered, so no re-init is needed. Side button B (G39) is the wake button because it sends nothing to the Commander. The front button also wakes the screen but still sends its press.

## 2026-12-14. Power off when USB power is gone

The owner asked for the device to turn off when it is not on fixed power. Firmware 0.1.9 polls AXP192 register 0x00 every second and publishes bit 7 (ACIN, assumed to be the USB-C input) as **USB power**. After USB has been gone for a configurable delay, it sets register 0x32 bit 7 to shut down. The AXP192 powers on again when input power returns. The power-off only arms after USB power has been seen since boot, so a wrong reading cannot cause a shutdown loop and a deliberate battery start stays on.

## 2026-12-14. Validate the pushed package, not only local copies

The 0.1.9 commit emptied `esphome/ble-button.yaml` by mistake. Local validation used a separate copy, so it passed while the owner's build failed with "Source for extension of ID 'commander_connected' was not found". After pushing, run `esphome config` against the git package form (`url`, `ref: main`, `files`, `refresh: always`) as well.

## 2026-12-14. Isolate gesture tests from normal use

0.1.11 adds manual trials to compare raw edges, gesture codes and combined packets without reflashing. S1, D3 and L3 differ only by gesture code. Keep the existing HA actions and physical button mapping until a vehicle test confirms a replacement. Reject trials during interval presses or active presses. Snapshot settings at start and cancel pending packets on loss of subscription.

## 2026-12-14. Do not read a template switch's own state in its turn_on_action

An optimistic template switch triggers `turn_on_action` before it publishes "on". The 0.1.7 auto-press loop checked `switch.is_on` first and exited at once, so auto press never pressed. The owner found it through the 0.1.12 countdown, which stayed at 0 s. 0.1.13 loops unconditionally and relies on `turn_off_action` to stop the script.

## 2026-12-14. Arm shutdown on the first USB reading

ESPHome 2026.11.3 generated set_trigger_on_initial_state(false) for USB by default. A boot with USB connected could therefore leave usb_power_seen false until a second insertion. Enable the initial callback on this sensor only. The existing guard still protects battery-only starts. Start the timer before waking the screen so its first frame shows the red countdown.

## 2026-12-14. Restore Auto press and separate USB presses

0.1.15 supersedes the earlier ALWAYS_OFF choice. Sync switch changes to flash and flush preferences before AXP192 shutdown. Restored Auto press waits an interval. Manual enable still acts immediately. The M5 USB sensor arms a single press on its initial powered reading or a rising edge. Wait for subscription and an idle sender. A pending USB press suppresses interval presses. Restart the interval after dispatching the single. Unplugging or disabling the USB option cancels the wait. BLE reconnects alone never rearm it.

## 2026-12-14. Set Auto press to 30 minutes

A saved template number takes priority over initial_value. Apply 1800 seconds once before scheduling and save a migration flag so subsequent edits survive restarts.

## 2026-12-14. Keep the device running offline

Wi-Fi and API client absence are expected in the car. A reboot after 15 minutes could repeat the USB press and reset the 30-minute schedule. Disable both reboot timers. Do not define an AP. If Device Builder adds a standard fallback AP locally, set its automatic timeout to zero before Wi-Fi setup.

## 2026-12-15. Allow the Commander connection to settle

The previous USB press could run immediately after the subscription write, before the B6 initialization exchange. This is a hypothesis, not a confirmed hardware diagnosis. Wait three seconds from subscription or the latest initialization reply. Do not require B6 on every reconnect. Use the existing S1 packet scheduler to log local transmission results and avoid retrying an ambiguous send. Only evaluate the first USB reading after the switches have restored.

## 2026-12-15. Sleep after ten minutes without detected motion

M5StickC Plus uses MPU6886 acceleration changes, independent of vehicle data. Quiet constant-velocity travel and stationary vibration can mislead this estimate. Use deep sleep for inactivity even with USB attached. Use GPIO35 (shared active-low open-drain MPU and AXP IRQ) plus GPIO39 (side button B). Suppress the synthetic USB rising edge on deep sleep resume unless the PMU recorded an insertion. Motion wake is a design default, not a confirmed hardware result. The ordinary unplug shutdown timer has priority.

References: [board schematic](https://m5stack-doc.oss-cn-shenzhen.aliyuncs.com/669/k016-p-StickC-Plus-sche.pdf), [MPU6886 section 5.1](https://m5stack.oss-cn-shenzhen.aliyuncs.com/resource/docs/datasheet/core/MPU-6886-000193%2Bv1.1_GHIC_en.pdf), [AXP192 IRQ registers](https://dl.linux-sunxi.org/AXP/AXP192%20Datasheet%20v1.13.pdf).

## 2026-12-15. Share the manual single press path at startup

The owner reported another missed press with no status visible. Arm from the first valid USB reading and subsequent insertions. Wait from the latest of arming, subscription and initialization reply. Use the same Press script as Home Assistant. TX DONE only indicates script completion. There is no vehicle acknowledgement or automatic retry.

## 2026-12-15. Neutral project name

Use BLE Button Bridge for the project and LINK for the display. Retain the BLE protocol fields required for pairing and preserve the original copyright notices. The M5StickC Plus entry point stays in place. The generic package is now ble-button.yaml.

## 2026-12-15. Reproduce the physical front button at startup

In 0.1.23 the USB gesture uses the same method as GPIO37, with a scheduled release after 150 ms. The previous Home Assistant Press sequence released after 10 ms and sent two additional packets. The owner confirmed that startup now works. Keep this sequence for USB startup. The test did not isolate timing from packet count. Avoid retries because there is no acknowledgement of the vehicle action.

## 2026-12-15. Configurable stillness delay

Use whole minutes in Home Assistant and seconds for the existing remaining-time sensor. Restart the countdown on a changed value to avoid an immediate disconnect when a shorter delay is selected. Keep the existing enable switch, thresholds and USB shutdown delay independent.

## 2026-12-15. Check stillness before switching to wake mode

Avoid comparing a wake-mode sample with a baseline obtained using a different filter and sample rate. After settling, clear the interrupt latch and check for a new wake event over 120 ms. Preserve USB and button checks. The old log confirmed cancellation but could not identify the failing condition.

## 2026-12-15. Configure all three wake thresholds

Use the [MPU6886 register map and sections 8.20–8.22](https://m5stack.oss-cn-shenzhen.aliyuncs.com/resource/docs/datasheet/core/MPU-6886-000193%2Bv1.1_GHIC_en.pdf#page=39) for the per-axis thresholds (0x20 through 0x22). Section 5.1 gives a conflicting starting address. Read each threshold back before arming the motion interrupt. Keep the existing threshold value of 8 and the normal stillness detection unchanged.

## 2026-12-15. Report wake evidence after network reconnection

Capture the ESP32 wake source, AXP192 power events and MPU6886 motion flags at boot before reconfiguring peripherals. GPIO35 is shared. Latched flags are evidence and can overlap. Do not infer motion from GPIO35 alone. Keep the report in RAM until the next boot. Publish to Home Assistant and repeat in the log after 15 seconds.

## 2026-12-15. Tune wake sensitivity separately from stillness

The X-axis flag after sleep warrants a controlled threshold test. Keep all axes active and leave the awake motion algorithm unchanged. Use a raw range of 1–64 for tuning, with 16 as a trial default and 8 available to reproduce the previous behavior.

## 2026-12-15. Opt-in vibration logging (superseded by 0.1.35)

Use the existing MPU6886 configuration and read its accelerometer FIFO in bursts. Aggregate active windows and retain one high-peak clip per block. Limit persistent records to 32 without changing the partition table. Keep the native API and Home Assistant History workflow. Delivery is best effort, with replay and checksum verification. The local analyzer is a statistical comparison tool. Speed and wheel order are unavailable. No cloud analysis or automatic vehicle actions are attached to the measurements.

## 2026-12-17. Scheduled single press

Use the two front button edges 200 ms apart only for scheduled single presses. The previous four notifications are a possible cause, not a confirmed diagnosis. Keep existing timing, skip behavior when disconnected, USB startup, manual enable, HA actions and other gestures. Cancel the pending release on disconnect.

The owner requested an opt-in Commander connection LED. Persist the switch and keep the on-screen connection indicator independent.

## 2026-12-20. Set Auto press to 5 minutes

The vehicle sometimes reverts regen to 100% while driving, and the owner's action sets a fixed 50% level. A 30-minute interval leaves the wrong setting for too long. 0.1.32 applies 300 seconds once using a new saved flag (`interval_300_applied`) that replaces the 1800-second migration, so later HA edits still survive restarts.

## 2026-12-22. Double press on USB removal

Reuse the owner-confirmed Home Assistant **Double press** script without changing its six packets or timing. Trigger on USB loss after a powered session or a recorded removal on wake. Keep the saved switch independent of startup, Auto press and battery shutdown. Require an idle, subscribed Commander and recheck power before dispatch. Reserve the final second for the gesture. Suppress scheduled presses through shutdown and do not replay an interrupted transmission. A BLE send has no vehicle acknowledgement.

## 2026-12-22. Select USB gestures independently

0.1.34 replaces the two USB switches with saved dropdowns. Default to Press on connection and Double press on removal. Read the old switch preferences before the first USB sample and preserve explicit opt-outs only when no selection has been saved. Keep option order stable because ESPHome persists the selected index. Use the existing 150 ms USB tap for Press and the regular Home Assistant scripts for Double press and Long press. Let a started gesture finish independently of cable changes. Reserve 1.5 seconds before shutdown for the longest sequence.

## 2026-12-22. Remove vibration diagnostics

The owner requested removal of vibration diagnostics. Remove the recorder, storage and transfer code, its Home Assistant entities and the offline analysis tools. Keep motion detection for stationary sleep and wake gestures. Leave previously saved data untouched.
