# M5StickC Plus settings and troubleshooting

[Install the YAML in ESPHome Device Builder and pair the Commander](../README.md#set-up-the-m5stickc-plus-in-home-assistant).

Open **Settings → Devices & services → ESPHome** in Home Assistant and select your M5Stick. The device saves its settings across restarts.

| Setting | Default | What it does |
| --- | --- | --- |
| USB connect gesture | Press | Sends the chosen gesture once after USB connection or a restart on USB, including firmware updates. A Bluetooth reconnect alone does not trigger a new press. |
| USB disconnect gesture | Double press | Sends the chosen gesture once when USB power is lost. Works independently of **Auto press** and **USB connect gesture**. |
| USB press delay | 10 seconds | Waits 1–90 seconds after the Commander subscribes. A new subscription or initialization reply restarts the delay. |
| Auto press | Off | Turning it on manually triggers a press immediately. After a restart it waits one full interval. |
| Auto press interval | 300 seconds | Sets the time between presses. Missed intervals while disconnected are skipped. |
| Auto press gesture | Press | Select Press, Double press or Long press. The last two use the corresponding Home Assistant button sequences. |
| Screen timeout | 30 seconds | Turns off the backlight. Set to 0 to keep the screen on. |
| Power off on battery | On | Shuts down after unplugging USB. Reconnect USB during the countdown to cancel. |
| Battery shutdown delay | 30 seconds | Sets the time from unplugging USB to shutdown. |
| Sleep when stationary | On | Enables the motion-based sleep timer, even on USB. |
| Stillness sleep delay | 10 minutes | Set 1–120 minutes in whole minutes. Changing the value restarts the countdown. |
| Wake motion threshold | 16 | Raw sensor setting from 1 to 64. Higher values require stronger motion to wake. The previous firmware used 8. |
| Motion wake press | Press | Gesture sent once when motion wakes the device from stationary sleep: Off, Press, Double press or Long press. Waits up to 120 s for the Commander, then 2 s of stable link. USB insertion and removal have their own actions and take priority over motion. |

Under **Configuration**, choose **Off**, **Press**, **Double press** or **Long press** independently for each USB event. **Press** uses the 150 ms front button tap. The other two gestures use the same scripts as their Home Assistant buttons. Choosing a value does not send a press. If an event is already waiting for the Commander, the latest choice applies. **Off** cancels that wait and leaves power management unchanged.

With **Auto press** and **USB connect gesture** enabled, the regular interval starts after the startup press. **Sleep when stationary** can put a stationary device to sleep before the first interval expires. Turn it off for a stationary Auto press test.

## Unplugging USB

The M5Stick waits 400 ms after detecting USB loss, checks that the Commander is ready and verifies that USB power is still absent. It sends the selected gesture once as soon as possible. A battery-only start does not trigger it. A USB removal reported by the power chip on wake takes priority over a motion wake press.

If the Commander is busy or disconnected, the M5Stick waits until 1.5 seconds before the shutdown deadline to allow time for a long press. If the link is still unavailable, shutdown proceeds without the gesture. Reconnecting USB cancels a pending gesture and shutdown. A gesture that has already started can finish and is never retried. Auto press pauses during this sequence and the rest of the shutdown countdown.

With **Power off on battery** disabled, the bridge still waits up to 30 seconds for the Commander. Set **USB disconnect gesture** to **Off** to disable just this action.

## Vibration logging

Firmware 0.1.29 adds **Vibration logging** under Configuration. It is off by default. Enable it on USB power and select **Save vibration sample** for a test clip. Use the [recording and CSV guide](../analysis/README.md) to review offline trips in Home Assistant and export data for analysis.

## Reading the screen

![Simulated M5StickC Plus screens](display-preview.png)

**CMD**, **Wi-Fi** and **HA** show Commander readiness, network and Home Assistant connectivity. Press side button B to wake the display without sending a press. The front button sends a press when connected.

The large **NEXT PRESS IN** timer is for Auto press. **POWER OFF IN** counts down to shutdown. **Z** shows time until sleep. For the startup press, check the bottom right corner or **USB press status** in Home Assistant.

| Display | Meaning |
| --- | --- |
| TX WAIT | Waiting for the Commander to enable notifications. |
| TX 10s | Counting down to the selected USB connect gesture. |
| TX BUSY | Waiting for the sender to become available. |
| TX DONE | The bridge finished the local gesture. Check whether the car responded. |
| TX FAIL | The transmission was interrupted. |
| TX OFF | USB connect gesture is set to Off. |
| NO USB | The device is running on battery. |
| RESUME | The device woke up without a new USB connection. |

## Updating an existing device

In 0.1.34, **USB connect gesture** and **USB disconnect gesture** replace the **Press on USB power** and **Double press on USB removal** switches. A saved disabled switch carries over as **Off**. A saved selection takes priority on later boots. If an automation used either switch, update it to use the corresponding select entity and `select.select_option`.

Use the [package block in the setup guide](../README.md#set-up-the-m5stickc-plus-in-home-assistant). Keep your device name and credentials. If you previously customized the 10-byte button ID, copy the same value to `bridge_button_id` under `substitutions`.

`refresh: always` checks GitHub when you build. Select **Install** to update the device. Firmware 0.1.17 had no TX indicator. From 0.1.21 onward look for **LINK** on the display and **USB press delay** in Home Assistant.

### If an older version returns after power-off

After a wireless update, leave USB connected for 90 seconds after the new firmware starts. Check **Logs** for `Boot seems successful`. Then unplug USB, wait for the full power-off countdown and reconnect. If the version changes back, look for `OTA rollback detected` in the boot log.

ESPHome normally confirms a new image after one minute. Earlier packages could cut power after 30 seconds on battery without notifying ESPHome. Starting with 0.1.22, the timed shutdown runs ESPHome's safe shutdown hooks first. A crash or sudden loss of battery power can still trigger rollback.

## If the Commander never becomes ready

Open **Logs** in ESPHome Device Builder. Look for `Commander connected` followed by `Commander notifications enabled`. A previously paired Commander may skip the initialization request. For **Press**, the startup gesture uses the physical front button path with a 150 ms hold. Check for `Front button down` and `Front button up` in the logs. If the countdown finishes and nothing happens, compare with a short tap on the front button.

## Driving without Wi-Fi

Bluetooth and Auto press run locally. The package does not start a Wi-Fi hotspot when the home network is out of range. Home Assistant controls and wireless updates require a network connection.

## Sleep when stationary (M5StickC Plus)

**Sleep when stationary** is on by default and saved locally. Set **Stillness sleep delay** under **Configuration** in Home Assistant. The M5Stick saves the delay across restarts. After that many minutes without detected motion it attempts to enter deep sleep, even on USB power. The **Stillness sleep remaining** sensor reports seconds. For a quick test set the delay to 1 minute and watch the logs as the timer expires. The device stops sending presses and disconnects from Wi-Fi and BLE. The power controller and motion sensor stay powered. The shorter battery shutdown timer still takes priority when USB is removed.

At 10 Hz, an acceleration change of at least 0.018 g relative to a slow three-axis average resets the timer. Missing or invalid data cannot count as stillness. Check **Stillness sleep remaining** in HA or the amber **Z m:ss** on the active screen. This detects motion of the device, not vehicle speed or Park. Smooth travel or vibration can cause false results. Disable the switch for bench testing or uninterrupted stationary use.

If the countdown keeps restarting, watch **Logs** in ESPHome Device Builder. Look for `Sleep cancelled:` followed by the reason, or `Sleep checks passed` followed by `Beginning sleep`. Starting with 0.1.26, a new motion interrupt reports X, Y and Z flags. A value of 1 identifies an axis that triggered the interrupt. During deep sleep the device stops sending updates. Confirm that it stays asleep before testing wake-up.

If the device reconnects immediately, open **Last wake reason** under **Diagnostics** in Home Assistant. Read it before restarting the device. GPIO35 is shared by the accelerometer and power chip. The report lists any motion axes and USB events seen at boot. GPIO39 is side button B. A reset such as a brownout is reported separately. An empty set of flags leaves the source on GPIO35 unresolved.

**Wake motion threshold** applies to all three axes at the next sleep attempt. It does not change the normal stillness countdown. If the device wakes immediately with a motion flag, try 32 and verify that normal movement still wakes it. If necessary, wake it with button B and lower the threshold.

Wake by moving the unit or pressing side button B. A motion or button wake with uninterrupted USB power should not send a new USB press. Auto press resumes from a fresh interval if enabled. A true USB insertion still uses the saved startup option. Wake the device before an OTA update.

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
