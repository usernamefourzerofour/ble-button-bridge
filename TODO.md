# Open work

## Verify USB gesture selectors (0.1.34)

Record bridge and ESPHome versions. With the car parked, assign distinct harmless actions. Confirm the defaults on a fresh install and Off after upgrading a disabled switch. Select Long press for connection and Press for removal, power cycle, check one action per event and confirm both selections survived. Check that either Off choice cancels only its own pending gesture. Restore the desired selections. For the default removal gesture also run the checks below.

## Verify double press on USB removal (0.1.33)

Park with distinct harmless actions. Confirm the standard HA **Double press** once and note firmware and ESPHome versions. Unplug with CMD green and check for exactly one matching action before power-off, including with Wi-Fi absent. Verify no competing Auto press. Test USB return while waiting for the Commander, a disconnected Commander through shutdown, a battery-only start, removal during sleep and a saved off setting. Check that USB startup still works after reconnecting.

## Regen setting reverts while driving

Owner report (2026-12-20, while driving, Auto press set to an action that lowers regenerative braking to 50%): the companion app sometimes shows regen back at 100%, and the change is noticeable in the braking. Owner report: the assigned action sets a fixed 50% level and is not a toggle, so a shorter interval is safe. Not yet known: the interval in use and what precedes the revert (Autopilot, a stop, Park, a fixed time). Proposed: if the action sets a fixed level, shorten the interval so a revert lasts at most a minute or two. Longer term, read the actual level and press only when it differs. Owner context (2026-12-20): an earlier chat concluded that the Commander is ESP32-based and that the companion app uses an encrypted connection (not verified in this repo), and the Commander can share the vehicle CAN bus over its own Wi-Fi hotspot. The owner does not expect the accelerometer idea to work. Options, in proposed order:
1. ~~Read CAN data from the Commander's Wi-Fi hotspot.~~ Ruled out for now. The companion app (owner screenshots, 2026-12-20) says the ScanMyTesla option shares CAN over the `S3XY_OBD` Wi-Fi using the Panda Wi-Fi protocol (default password 12345678), but enabling it "will temporarily disconnect your S3XY devices until you either disable it manually or the Commander restarts", due to limited memory, and warns of delayed button execution. The virtual button would be disconnected while CAN sharing is on, so this cannot run alongside it. Original note: The M5 is in the car and out of home Wi-Fi range while driving, so it could join the hotspot there (ESPHome supports several networks) and run the logic locally. First step: enable the hotspot, note which apps the Commander says it supports, and find the transport and protocol. Then find the signal that shows the regen level. Open questions: whether switching networks affects HA and OTA at home, and whether the hotspot affects the Commander.
2. Connect to the Commander over BLE like the companion app (service `5857a678-87c6-11eb-8dcd-0242ac130003`). Likely a long shot if the link is encrypted at the application level.
3. Listen on the CAN bus directly with a transceiver on the ESP32 TWAI controller. Extra hardware and a tap point.

## Verify motion wake press (0.1.31)

Park with a harmless action assigned and **Motion wake press** on Press. Use a 1-minute Stillness sleep delay. After sleep, move the device and check the log for `Motion wake: press armed` and `Motion wake: sending Press`, one action in the car and **Last wake reason** showing GPIO35 with a motion flag. Check that button B and USB insertion wakes do not send it, that Off disables it, and that the setting survives a restart. Record firmware and ESPHome versions.

## Verify 0.1.30 interval tap

Park with a harmless action assigned. Record firmware and ESPHome versions. Check one action per scheduled Press, distinct from manual enable or USB startup. Check release if Auto press is disabled during a tap. Restore the original interval. Check that the LED defaults off, responds immediately to the switch while connected, goes dark on disconnect and respects the selection after reboot.

## Verify vibration logging (0.1.29)

Follow the [first test](analysis/README.md#first-test) on USB. Check RMS at rest, clip orientation, FIFO errors and stable USB startup presses. Disconnect Wi-Fi during recording, restore it, export Vibration archive from History and verify that the viewer reports complete records. Test a power cycle, a stationary sleep and a replay. Compare several drives using the same rigid mount before interpreting changes.

Check that 0.1.22 survives a USB power cycle after installation. Keep power connected for 90 seconds for the baseline. Separately test a fresh OTA installation with a normal timed shutdown before 60 seconds. Check logs for rollback and verify Commander pairing. Repeat the USB startup test below.

## Test wake threshold (0.1.28)

Use a one-minute delay and a threshold of 16. Leave the parked device untouched for three minutes. Verify that updates stop and that normal movement wakes the device. If it wakes immediately with a motion flag, repeat with 32. If normal movement fails, use button B and lower the threshold. Restore the normal delay after testing.

After a stationary sleep attempt, record Last wake reason if the unit returns online without intervention. Distinguish GPIO35 and its latched flags from GPIO39 or a reset. If it stays asleep, wake with button B and check the report.

Set Stillness sleep delay to 1 minute in Home Assistant. Confirm a fresh countdown and check that the setting survives a restart. Record X/Y/Z flags if a motion interrupt cancels sleep. Check for a specific Sleep cancelled reason or Sleep checks passed followed by Beginning sleep. Confirm that updates stop and test waking with side button B. Restore the 10-minute default for the longer test.

With USB attached, Auto press off and a harmless action selected, leave the device stationary. Check the HA countdown, then move it just before ten minutes and verify the timer resets. After ten uninterrupted minutes verify the screen, BLE and Wi-Fi turn off. Test motion and side button B separately. Check that neither produces a USB startup press. Check removal of USB during sleep, the existing shutdown delay and subsequent USB insertion. Check a normal drive for false sleep and a parked car for false wakeups. Record hardware and ESPHome versions.

## USB startup edge cases

The owner confirmed the normal startup press after the 0.1.23 change. Test disconnect during the wait, cancellation on unplug, and wake without USB insertion.

## Verify offline use (0.1.17)

With the vehicle parked, USB power stable and a harmless action selected, keep Wi-Fi unavailable for over 30 minutes. Confirm no fallback SSID appears, no extra startup press occurs around 15 minutes, and the scheduled press runs at the configured interval (300 seconds by default) with the Commander ready. Repeat with Wi-Fi available but no API clients. Restore connectivity and check HA reconnects without a restart.

## 1. Gesture diagnostics if a regression occurs

Start with [the 0.1.11 tests](esphome/README.md#gesture-tests-0111). Record firmware and ESPHome versions, packet delays and vehicle actions for S1–S3, then D1–D4 and L1–L4. Compare with the regular HA buttons below.

The owner confirmed both regular HA gestures on 2026-12-22. The current sequences were introduced in 0.1.6. Keep pairing and the physical button path as the baseline. With the car parked and the screen showing `Commander ready`, assign a known-working action such as cabin lights to one gesture at a time. Trigger the HA button once per trial.

- Double press: `01 → 00 → 01 → 00 → C1 02 → 00`. The five gaps are 100, 150, 100, 10 and 10 ms. Expect six `Double press TX` log lines.
- Long press: `01 → C3 01 → 00`. The gaps are 1000 and 10 ms. Expect three `Long press TX` log lines.

The 0.1.4 baseline sent `C1 02` and `C3 01` alone, as in the reference sketch, and the double-press action did not run. 0.1.6 copies the structure of the working single press (`01 → 00 → C1 01 → 00`), including the closing `00`. A local successful return shows acceptance for transmission. The action in the vehicle is the acceptance check. If a candidate fails, compare with a known-good physical LINK Button or equivalent verified reference trace before settling on a packet sequence.

## 2. Verify saved Auto press and USB insertion (0.1.16)

Confirm the first boot on 0.1.32 sets 300 seconds before testing a shorter interval. Confirm the shorter interval survives a second boot. Restore 300 seconds after testing.

Use a parked vehicle and a harmless action. Set a 10 s interval. Set USB disconnect gesture to Off to isolate startup. Test all four combinations of Auto press on/off and USB connect gesture Press/Off across full power loss. Check the saved settings. With USB press enabled, let the Commander subscribe after 25 s. Expect one single press after the settling period, then a full 10 s before the selected gesture if Auto press is on. Reconnect BLE alone and verify no extra single. Unplug before subscription or turn the USB option off while waiting and check cancellation. With USB press disabled and Auto press restored on, check only the regular interval. Also check a battery-only start and USB reinsertion before shutdown.

## 3. Check the screen timeout (0.1.8)

Set **Screen timeout** to 10 s. Expect the backlight off after 10 s while the red LED, HA entities and auto press keep working. Side button B should wake it without a Commander action. Check that the drawn content is current within about 1 s of waking.

## 4. Power-off on battery

Prior test on 0.1.10 (owner report and log, 2026-12-14): unplugging USB started the countdown, the device powered off and started again when USB was plugged back in. The USB-C port shows up as AXP192 status 0x01 when unplugged; the plugged-in value is not logged yet. On 0.1.14 boot with USB attached, wait for USB on screen and unplug once with Power off on battery enabled. Verify the red countdown appears immediately and that reconnecting cancels it. Unplug again and allow shutdown to complete. Confirm a battery-only start stays on. Record ESPHome and firmware versions.

## 5. Connect the physical button

Test the physical front button separately. Check single, double and long presses for one action per gesture before changing the raw down/up mapping.

## 6. Revisit hold-to-pair separately

Deferred. Keep automatic advertising as the baseline until gesture tests are complete. Reintroduce a pairing gesture only as a separate change with hardware checks for initial pairing, reconnect and remove/re-add.
