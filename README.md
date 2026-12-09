# ESP32 Sonar Radar

An ultrasonic radar built on an ESP32. A servo sweeps an HC-SR04 sensor from 0° to 180°. Detected objects are drawn on an OLED screen as a radar sweep and also sent over Serial.

<p align="center">
  <img src="images/photo_2026-12-09_00-27-46.jpg" alt="ESP32 sonar radar" width="400">
</p>

## Hardware

- ESP32 DevKit (`esp32dev`)
- HC-SR04 ultrasonic sensor
- Servo (SG90, MG90S or similar)
- 128×64 SH1106 OLED, SPI
- 1 kΩ and 2 kΩ resistors for the voltage divider on ECHO

## Wiring

| Module      | Pin    | ESP32                  |
|-------------|--------|------------------------|
| HC-SR04     | VCC    | 5V / VIN               |
|             | GND    | GND                    |
|             | Trig   | GPIO 26                |
|             | Echo   | GPIO 27 via divider    |
| Servo       | Signal | GPIO 14                |
|             | Power  | 5V                     |
|             | GND    | GND                    |
| OLED SH1106 | MOSI   | GPIO 23                |
|             | SCK    | GPIO 18                |
|             | CS     | GPIO 5                 |
|             | DC     | GPIO 12                |
|             | RES    | GPIO 13                |

**Divider on ECHO.** The HC-SR04 outputs 5 V on ECHO, but ESP32 inputs are 3.3 V only:

```
Echo ── 1 kΩ ──┬── GPIO 27
               │
             2 kΩ
               │
              GND
```

> **Note:** the build in the photo has ECHO connected directly to GPIO 27 without the divider. It works, but it can damage the pin over time. Do this at your own risk.

All modules must share a common ground.

## Build and flash

The project uses [PlatformIO](https://platformio.org/). The radar firmware is the `rx` environment (`src/rx.cpp`):

```sh
pio run -e rx -t upload -t monitor
```

The port is set in `platformio.ini` (`upload_port` / `monitor_port`, default `/dev/ttyUSB0`).

## How it works

1. **Self-test.** On startup the sonar takes 10 readings with the servo still. The result goes to Serial and is shown on the screen for 2 seconds:
   - `Sonar OK`: the sensor responds.
   - `No echo: check wiring`: no echo is received.
   - `ECHO stuck HIGH!`: the ECHO line stays HIGH.
2. **Sweep.** The servo sweeps back and forth in steps of `ANGLE_STEP`. At each angle it takes `PINGS_PER_STEP` readings and keeps the closest valid one.
3. **Screen.** The display shows:
   - a half-circle with range rings and radial lines every 30°;
   - the moving sweep line;
   - detected objects as dots, kept until the beam passes that angle again;
   - the current angle and distance.

## Serial output

Baud rate 115200. One line per step:

```
angle,distance_cm
```

| Value | Meaning                       |
|-------|-------------------------------|
| `> 0` | distance to the object, cm    |
| `-1`  | no echo, nothing detected     |
| `-2`  | ECHO stuck HIGH (error)       |

## Settings

Set with `#define`s at the top of `src/rx.cpp`:

| Parameter         | Default | Description                               |
|-------------------|---------|-------------------------------------------|
| `TRIG_PIN`        | 26      | Trig pin                                  |
| `ECHO_PIN`        | 27      | Echo pin                                  |
| `SERVO_PIN`       | 14      | servo signal pin                          |
| `MAX_DIST_CM`     | 200     | distance shown at the edge of the screen  |
| `ANGLE_STEP`      | 2       | sweep step, degrees                       |
| `SERVO_SETTLE_MS` | 20      | delay after moving before measuring, ms   |
| `PINGS_PER_STEP`  | 2       | readings per angle                        |
| `PING_GAP_MS`     | 30      | delay between readings, ms                |
| `ECHO_TIMEOUT_US` | 30000   | echo timeout, µs                          |
| `MIRROR`          | false   | mirror the display horizontally           |

## Troubleshooting: radar doesn't detect objects

If every Serial line is `angle,-1`, check in this order:

- **Trig and Echo aren't swapped.** Check the labels printed on the module itself.
- **Sensor power is 5 V.** The HC-SR04 doesn't work on 3.3 V.
- **Ground is shared** between the sensor and the ESP32.
- **Divider values are right:** 1 kΩ in series and 2 kΩ to GND. With other values the pin voltage may never reach HIGH.
- **Test object is suitable:** something hard and flat, 10–150 cm away and facing the sensor. Soft or angled surfaces reflect ultrasound poorly.

If you get `-2` or `ERR!` on the screen, check the divider and the ground.
