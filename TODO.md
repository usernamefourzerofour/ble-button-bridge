# Open work

## 1. Verify the double- and long-press BLE sequences

Start with [the 0.1.11 tests](esphome/README.md#gesture-tests-0111). Record firmware and ESPHome versions, packet delays and vehicle actions for S1–S3, then D1–D4 and L1–L4. Compare with the regular HA buttons below.

Regular HA candidates implemented in firmware 0.1.6. Build and hardware result pending. Keep pairing and the physical button path as the baseline. With the car parked and the screen showing `Commander ready`, assign a known-working action such as cabin lights to one gesture at a time. Trigger the HA button once per trial.

- Double press: `01 → 00 → 01 → 00 → C1 02 → 00`. The five gaps are 100, 150, 100, 10 and 10 ms. Expect six `Double press TX` log lines.
- Long press: `01 → C3 01 → 00`. The gaps are 1000 and 10 ms. Expect three `Long press TX` log lines.

The 0.1.4 baseline sent `C1 02` and `C3 01` alone, as in the reference sketch, and the double-press action did not run. 0.1.6 copies the structure of the working single press (`01 → 00 → C1 01 → 00`), including the closing `00`. A local successful return shows acceptance for transmission. The action in the vehicle is the acceptance check. If a candidate fails, compare with a known-good physical S3XY Button or equivalent verified reference trace before settling on a packet sequence.

## 2. Check interval auto-press (0.1.7)

Set **Auto press interval** to a short value such as 10 s, keep **Auto press gesture** on Press, and turn on **Auto press**. Expect `Sending single press` right away and then once per interval, with one action per press in the car. Turn it off and confirm the presses stop. Restart the device and confirm the switch comes back off.

## 3. Check the screen timeout (0.1.8)

Set **Screen timeout** to 10 s. Expect the backlight off after 10 s while the red LED, HA entities and auto press keep working. Side button B should wake it without a Commander action. Check that the drawn content is current within about 1 s of waking.

## 4. Power-off on battery

Prior test on 0.1.10 (owner report and log, 2026-12-14): unplugging USB started the countdown, the device powered off and started again when USB was plugged back in. The USB-C port shows up as AXP192 status 0x01 when unplugged; the plugged-in value is not logged yet. On 0.1.14 boot with USB attached, wait for USB on screen and unplug once with Power off on battery enabled. Verify the red countdown appears immediately and that reconnecting cancels it. Unplug again and allow shutdown to complete. Confirm a battery-only start stays on. Record ESPHome and firmware versions.

## 5. Connect the physical button

Once the BLE sequence for each gesture works, connect the physical button to the validated implementation. Retest single, double and long presses and confirm one action per gesture.

## 6. Revisit hold-to-pair separately

Deferred. Keep automatic advertising as the baseline until gesture tests are complete. Reintroduce a pairing gesture only as a separate change with hardware checks for initial pairing, reconnect and remove/re-add.
