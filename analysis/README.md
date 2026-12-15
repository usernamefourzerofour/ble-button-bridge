# Vibration logging on the M5StickC Plus

Install the [ESPHome package](../README.md#set-up-the-m5stickc-plus-in-home-assistant) in Home Assistant. Firmware 0.1.29 adds optional recording. No extra service or automation is required. Leave the normal Home Assistant Recorder enabled for **Vibration archive**.

## First test

1. Place the M5Stick on a firm surface, connect USB power and keep it awake on home Wi-Fi. For a bench test, disable **Press on USB power** and **Auto press** if you do not want button actions.
2. On the ESPHome device page, enable **Vibration logging** under Configuration. Wait for **Vibration logger** to show **Recording**.
3. Select **Save vibration sample** and gently move the unit during the next two seconds. This records a new 2.56-second clip even if there is no movement. It sends no Commander action.
4. Allow about 30 seconds for an empty queue, longer if there are previous records. **Vibration pending** should return to zero. The **Vibration archive** state starts with `VB1|`.
5. In Home Assistant **History**, select only **Vibration archive** and export the CSV. Include the whole transfer, including when you came home. Keep this CSV as your original.
6. Download [vibration.html](vibration.html) with the GitHub download button and open the saved file in a browser. Select **Open history CSV**. Alternatively use **Try simulated data** to explore the charts. No data leaves the browser.
7. Save **summaries.csv** and **acceleration.csv** for offline or AI analysis. The first file contains one row per recording. The second contains all three axes for each retained clip. Join by boot and sequence. You can also give an analyst the original History export and this decoder.

## During a trip

Secure the device rigidly in a consistent orientation. A loose cable, a soft mount or a change of position can dominate the measurements. The device records when enabled, awake and USB-powered. It does not need Wi-Fi or a Commander connection for sampling. The setting persists. Disabling it stops recording and transfer. It does not delete history.

The normal stillness timer still applies. Smooth travel may be mistaken for stillness. Disable **Sleep when stationary** for uninterrupted tests, then restore it. Avoid changing settings while driving.

| Home Assistant entity | Meaning |
| --- | --- |
| Vibration RMS | Combined RMS of active windows in the current or most recently completed interval, in thousandths of g |
| Vibration peak | Largest magnitude after subtracting the mean of each axis in each window, in thousandths of g |
| Vibration dominant frequency | Strongest combined FFT bin from about 1 to 20 Hz |
| Vibration logger | Off, Idle, Recording, Capturing, Recording with gaps or an error |
| Vibration pending | Number of saved records waiting for transmission, up to 32 |
| Replay vibration archive | Resends the last 32 retained records, including previously sent ones |

The three live metrics refresh every 10 seconds when connected. For measurements collected away from home, use **Vibration archive**. The device sends one packet per second over the existing ESPHome API when an API client subscribes to states. Keep API encryption enabled. This works locally without an external AI service.

## What is saved

The MPU6886 is configured for nominal 100 Hz, ±2 g, with its existing 21.2 Hz low-pass filter. The FIFO provides three signed axes plus temperature. Temperature is discarded. The normal motion detector continues to use its existing settings. Each 256-sample window spans 2.56 seconds. A window is active at a combined mean-removed RMS of at least 6 mg. Quiet windows are excluded from vibration metrics, except for manual samples.

A block spans up to 117 windows (about five minutes). After activity, 12 quiet windows close a block early. Stopping, a manual capture, planned sleep or normal shutdown also closes a block. Only completed windows count. A block with no active windows is discarded. Each saved block contains aggregate statistics and the single window with the highest dynamic peak. The raw clip includes gravity. A sudden loss of power can lose the current unsaved block.

The rolling store uses 32 keys in a separate NVS namespace on the existing flash partition. It leaves space for settings and needs no repartitioning. Capacity is about 160 minutes of full blocks, less for short trips and manual clips. The oldest record is overwritten when full, even if unsent. Archive important data separately. Recording uses flash write cycles.

An API subscriber does not guarantee a database write. A pending count of zero means transmission finished. If rows are missing, temporarily disable stationary sleep, keep USB power and Wi-Fi connected, select **Replay vibration archive** and allow about 10 minutes for a full queue. Export a time range covering the replay. The decoder deduplicates repeats, checks the clip checksum and skips incomplete recordings. Recorder retention limits still apply. **Storage error** means the device could not save or retrieve data. **FIFO error** or repeated gaps indicate sampling problems. Capture ESPHome logs and report these before drawing conclusions.

## Reading the results

- The UTC start time is approximate when a clock is available. If absent, use milliseconds since boot. Home Assistant history timestamps are upload times. Never join separate boots by uptime alone.
- Summaries include active and total windows, per-axis and combined RMS, peak, dominant frequency, four approximate RMS bands (1–4, 4–8, 8–14 and 14–20 Hz), gap count, clipped samples and a manual recording flag. The FFT uses a Hann window. A gap discards the incomplete sample window. The spectrum in the viewer describes only the retained clip.
- The viewer compares RMS with up to 20 previous valid blocks, requiring at least five. It flags an increase greater than all three limits of 25% of the median, 3 mg and three scaled median absolute deviations. It skips short, clipped or interrupted blocks. This is a statistical screening rule. Speed, tire pressure, payload, road surface and mounting can all change the result.
- No vehicle speed, wheel RPM, GPS or vehicle fault codes are collected. A vibration change does not establish a mechanical fault. Record comparable routes, speeds and conditions separately. Keep observations about real symptoms separate from the measurements.

## Example request for an AI reviewer

> Compare these recordings with earlier runs under similar conditions. Exclude clipped, interrupted and manual samples from the baseline. Identify recurring changes by axis and frequency band. Separate isolated road impacts from sustained vibration where the evidence allows. Report the recording IDs, size of the change, possible confounders and an appropriate follow-up measurement. Explain what cannot be inferred.

## Reproduce the software check

From the repository root, build the test with the stub include path below. The optional argument writes simulated Home Assistant history to standard output. The fixture uses a 12.5 Hz X-axis sinusoid and 1 g on Z. Open the resulting CSV in the viewer and expect 256 samples, about 70.7 mg RMS and 100 mg peak.

```sh
g++ -std=c++17 -Itests/ride_stubs tests/vibration_test.cpp -o /tmp/vibration_test
/tmp/vibration_test demo > /tmp/simulated.csv
```
