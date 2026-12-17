# NM1801xx Multimodal Sensing

## About
NM1801xx Multimodal Sensing is an application that showcases digital
signal-processing (DSP), edge-AI, and multi-RAT communication (MeshConnect and
BLE) on the NM1801xx platform.

The application is designed to run on Northern Mechatronics' multimodal
sensing reference hardware.  It performs fall detection using
an IMU, acoustic signature detection using DSP and Tensorflow, and
 broadcast a notification whenever a fall or an acoustic signature is detected.

## Hardware Requirements

* Northern Mechatronics multimodal sensing demo kit.
* Segger J-Link for flashing and debugging
* USB cable (for CLI access)

## Software Requirements

* Microsoft Visual Studio Code
* Software prerequisites (see our [Getting Started](doc/getting_started.md) guide for details)

## Quick Start

### Serial Port Settings

| Parameter    | Value  |
| ------------ | ------ |
| Baudrate     | 921600 |
| Data bits    | 8      |
| Parity       | None   |
| Stop bits    | 1      |
| Flow Control | None   |

### Button Press Handling

| Button | Sequence     | Descripton                             |
| ------ | ------------ | -------------------------------------- |
| 0      | single press       | trigger telemetry transmit             |
| 0      | double short press | toggle acoustic signature detection    |
| 0      | double long press  | toggle fall detection                  |
| 1      | single press | start BLE advertisement (for 1 minute) |
| 1      | triple press | reboot the device                      |

### LED Control

| LED       | Blink Pattern | Description                                                                          |
| --------- | ------------- | ------------------------------------------------------------------------------------ |
| Red       | Breathing     | device is searching or instantiating a MeshConnect network                           |
| Red       | triple blink  | device is a MeshConnect network leader                                               |
| Red       | double blink  | device is a MeshConnect routing capable node                                         |
| Red       | single blink  | device is a MeshConnect child node                                                   |
| Blue      | rapid blink   | BLE is advertising or connected                                                      |
| Green     | Breathing     | Charging active                                                                      |
| Green     | single blink  | Fall detection is active                                                             |
| Green     | double blink  | acoustic signature detection is active                                               |
| Green     | triple blink  | both fall detection and acoustic signature detection are active                      |
| Large RGB | colour cycle  | Signal detected indicating either a fall or an acoustic signature event had occurred |
| Large RGB | double green  | A signal detected transmission is received                                           |
| Large RGB | flashing blue | Device identify request received                                                     |

### Triggering an Event

#### Fall Detection
To trigger a fall detection, drop the device in free fall for about 1m.  Ensure
the device lands on a soft surface to avoid damage.

#### Acoustic Signature Detection
To trigger an acoustic signature detection:
1) Verify that acoustic detection is active by ensuring the green LED double blinks.
2) If not, single press button 0.
3) Once acoustic detection is active, clap your hands or snap your fingers near the microphone.
4) If the sound signal is detected, the large RGB LED will illuminate with a colour cycle.

In this example, the included Tensorflow Lite for Micro (TFLM) model is tuned to
the mid frequency range of a clap.