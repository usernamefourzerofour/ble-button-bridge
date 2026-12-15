# BLE Button Bridge

An independent Bluetooth button bridge for Home Assistant. Use [ESPHome](esphome/README.md) on an M5StickC Plus or the Linux add-on below.

## Why I built this

I wanted to trigger a button press from Home Assistant and automate a few things, like pressing once when the Commander is ready after power-up or repeating a press at a set interval.

This project isn't meant to replace buying the official [S3XY Buttons](https://www.enhauto.com/pages/buttons). I wholeheartedly recommend them. Enhance Auto makes fantastic hardware, and I think the people behind it deserve to be paid for their work.

## Credits

This bridge builds on [Beat-YT/s3xy-virtual-button](https://github.com/Beat-YT/s3xy-virtual-button). Thank you, Beat, for figuring out how the button communicates over Bluetooth and sharing your ESP32 implementation under the [MIT license](LICENSE).

## Linux and MQTT

Existing add-on users should stop the previous installation first. The new add-on slug and MQTT node are `ble_button`. Review MQTT topics and automation entity IDs after migrating.

A Linux machine with Bluetooth (e.g. the Home Assistant host or a Raspberry Pi) pretends to be an
`ENH_BTN` button, and Home Assistant gets three buttons via MQTT: **Press**, **Double press** and
**Long press**, plus a sensor showing whether the Commander is connected.

## Requirements
- Linux with BlueZ and a Bluetooth adapter **within BLE range of the car** (typically ~10 m)
- An MQTT broker in Home Assistant (e.g. the Mosquitto add-on) + the MQTT integration
- Preferably an adapter that Home Assistant's Bluetooth integration is *not* using at the same time

## Install as a Home Assistant add-on (Home Assistant OS)
1. *Settings → Add-ons → Add-on store → ⋮ → Repositories*, and add
   `https://github.com/usernamefourzerofour/ble-button-bridge`
2. Install **BLE Button Bridge** and start it. The MQTT login is fetched from Mosquitto automatically.
3. See the add-on's *Documentation* tab for options and pairing.

## Alternative: an ESP32 with ESPHome
If the Home Assistant machine is too far from the car, put an ESP32 close to the car instead.
See [`esphome/README.md`](esphome/README.md).

## Manual install (Raspberry Pi OS / Debian, without HA OS)
```bash
sudo mkdir -p /opt/bridge && sudo cp ble_button/ble_bridge.py ble_button/requirements.txt /opt/bridge/
sudo python3 -m venv /opt/bridge/venv
sudo /opt/bridge/venv/bin/pip install -r /opt/bridge/requirements.txt
# Create /etc/ble-button.env as root (mode 600). Set MQTT_HOST and, if required,
# MQTT_USER and MQTT_PASS, one NAME=value per line. Keep this file local.
sudo cp ble-button.service /etc/systemd/system/
sudo systemctl daemon-reload && sudo systemctl enable --now ble-button
journalctl -u ble-button -f
```

## Pairing
1. Start the add-on/service. It advertises as `ENH_BTN`.
2. On the Commander: **Buttons -> Add Button**.
3. The log should show `Commander initialized`, and in HA "Commander connected" changes to *Connected*.

## Usage in HA
The buttons are called e.g. `button.ble_button_bridge_press`, so they can be used in automations, scripts and dashboards:
```yaml
action: button.press
target:
  entity_id: button.ble_button_bridge_press
```

## Troubleshooting
- No pairing: run `bluetoothctl show` and check `Powered: yes`. Try `BT_ADAPTER=hci1` for a USB dongle.
- Presses do nothing: the Commander must be connected (see the sensor), and the car must be nearby.
