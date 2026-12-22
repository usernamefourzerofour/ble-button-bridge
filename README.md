# BLE Button Bridge

Trigger a Commander button from Home Assistant using an M5StickC Plus running ESPHome. The M5Stick talks to the Commander over Bluetooth. Choose separate gestures for USB connection and removal in Home Assistant. The M5Stick runs these and the optional Auto press timer locally, even away from home Wi-Fi.

## Why I built this

I wanted to trigger a button press from Home Assistant and automate a few things, like pressing once when the Commander is ready after power-up or repeating a press at a set interval.

This project isn't meant to replace buying the official [S3XY Buttons](https://www.enhauto.com/pages/buttons). I wholeheartedly recommend them. Enhance Auto makes fantastic hardware, and I think the people behind it deserve to be paid for their work.

## Set up the M5StickC Plus in Home Assistant

1. Open **ESPHome Device Builder** (2026.11 or newer) in Home Assistant. Select **Edit** on your M5StickC Plus. For a new device, choose **New Device** first.
2. Keep the device name, Wi-Fi, API and OTA settings generated for your device. Check that the `esp32` section uses `board: m5stick-c` and the `esp-idf` framework. See the [complete device YAML](esphome/example-m5stickc-plus.yaml) for the layout.
3. Paste this block at the end of the YAML. If you already have `packages:`, add or replace just the bridge entry under it.

```yaml
packages:
  bridge:
    url: https://github.com/usernamefourzerofour/ble-button-bridge
    ref: main
    files: [esphome/m5stickc-plus.yaml]
    refresh: always
```

4. Select **Save → Install**. Use USB for the first installation. For updates, select **Wirelessly** while the device is awake and connected to Wi-Fi.
5. In Home Assistant, open **Settings → Devices & services** and add the discovered ESPHome device if prompted.

## Pair and test

On the device page in Home Assistant, open **Configuration**. For each USB event choose **Off**, **Press**, **Double press** or **Long press**.

| Setting | Default | When it runs |
| --- | --- | --- |
| USB connect gesture | Press | Once the Commander is ready after USB connection or a restart on USB, including an update |
| USB disconnect gesture | Double press | When USB power is removed, before shutdown |

For a manual pairing test, set both to **Off** and leave **Auto press** off.

1. With the car parked and awake, place the M5Stick near the Commander. In the Enhance Auto app, open **Buttons → Add Button**. Skip this step if the Commander is already paired.
2. Assign a harmless, easy-to-see action to a single press. Wait for **READY** on the M5Stick.
3. Open the device in Home Assistant and select **Press**. Check that the action runs once.

To test startup, set **USB connect gesture** to **Press**, unplug USB, wait for the device to power off and reconnect it. Watch the bottom right corner for **TX WAIT**, a 10-second countdown once connected, then **TX DONE**. Check the actual response in the car. TX DONE only confirms that the local script finished.

To test removal, assign a harmless, distinct action to **Double press**. Check it once in Home Assistant. Set **USB disconnect gesture** to **Double press**, wait for the green **CMD** dot and unplug USB. The same action should run once during the power-off countdown.

See [settings and troubleshooting](esphome/README.md) for Auto press, sleep, display indicators and updates.

## Optional vibration logging

Enable **Vibration logging** on the M5StickC Plus device in Home Assistant. The bridge records three-axis acceleration on USB power and transfers retained clips and statistics to **Vibration archive** when connected. The feature is off by default. See the [one-minute setup and CSV guide](analysis/README.md) and [offline viewer](analysis/vibration.html). This experimental feature helps compare trips and cannot diagnose a vehicle fault on its own.

## Credits

This bridge builds on [Beat-YT/s3xy-virtual-button](https://github.com/Beat-YT/s3xy-virtual-button). Thank you, Beat, for figuring out how the button communicates over Bluetooth and sharing your ESP32 implementation under the [MIT license](LICENSE).
