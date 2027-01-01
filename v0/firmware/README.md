# Firmware

One program for the ESP32-S3. It talks to the servo drive over RS485, keeps the motor enabled with a stream of pulses, and serves the
phone page over its own Wi-Fi. Setup is in [firmware-setup](../../docs/firmware-setup.md).

**State:** it compiles for the ESP32-S3 with Arduino core 2.0.17, and passes its tests against a simulated drive. It has never run on a
board or moved a motor.

## Modes

The weight you set is the weight at the start of a rep. "Extra" goes from 0 to 100%, and the total never passes the 100 kg limit.

| Mode | 40 kg with 25% |
|---|---|
| Constant | 40 kg all the way |
| Eccentric | 40 kg out, 50 kg on the way back, from the first rep |
| Chain | 40 kg at the bottom, rising evenly to 50 kg at the top |
| Band | The same, with most of the rise near the top |
| Reverse chain | 40 kg at the bottom, falling evenly to 30 kg at the top. It never goes below a fifth of the set weight |
| Rowing | A simulated flywheel, with gear and drag |

Chain, band and reverse chain need to know your range. **The first rep has the plain weight and measures it**; the effect then fades in and
follows you if your range changes. It works wherever you stand, also if you walk out after pressing start.

## Files

| File | What |
|---|---|
| `src/main.cpp` | Pins, Wi-Fi, web page, and the control task that runs 1000 times a second |
| `include/machine.h` | The machine: start-up checks, sets, faults, motor heat |
| `include/machine_config.h` | Everything you change for your build |
| `include/control_core.h` | Force control and its limits, from Joulvo Open, with changes |
| `include/a6_drive.h`, `modbus_rtu.h` | The servo drive's registers and protocol |
| `include/row_mode.h`, `weight_gate.h` | Rowing, and easing into the weight, from Open Workout System |
| `include/rep_counter.h` | Counts reps from any starting position, and measures their range |
| `include/web_page.h` | The phone page |
| `include/screen_link.h` | The text lines between the machine and its [screen](../display/); both programs use this file |
| `include/screen_bridge.h` | Turns those lines into commands and status |
| `test/` | Tests that run on a computer |

```sh
./test/run.sh   # tests, needs g++ or clang++
pio run         # build, after you have made include/secrets.h
```

GPL-3.0-only, except `row_mode.h` and `weight_gate.h` (MIT). See [CREDITS.md](../../CREDITS.md).
