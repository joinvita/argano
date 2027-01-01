# Firmware

One program for the ESP32-S3. It talks to the servo drive over RS485, keeps the motor enabled with a stream of pulses, and serves the
phone page over its own Wi-Fi. Setup is in [firmware-setup](../../docs/firmware-setup.md).

**State:** it compiles for the ESP32-S3 with Arduino core 2.0.17, and passes its tests against a simulated drive. It has never run on a
board or moved a motor.

| File | What |
|---|---|
| `src/main.cpp` | Pins, Wi-Fi, web page, and the control task that runs 1000 times a second |
| `include/machine.h` | The machine: start-up checks, sets, faults, motor heat |
| `include/machine_config.h` | Everything you change for your build |
| `include/control_core.h` | Force control and its limits, from Joulvo Open, with changes |
| `include/a6_drive.h`, `modbus_rtu.h` | The servo drive's registers and protocol |
| `include/row_mode.h`, `weight_gate.h` | Rowing, and easing into the weight, from Open Workout System |
| `include/rep_counter.h` | Counts reps from any starting position |
| `include/web_page.h` | The phone page |
| `include/screen_link.h` | The text lines between the machine and its [screen](../display/); both programs use this file |
| `include/screen_bridge.h` | Turns those lines into commands and status |
| `test/` | Tests that run on a computer |

```sh
./test/run.sh   # tests, needs g++ or clang++
pio run         # build, after you have made include/secrets.h
```

GPL-3.0-only, except `row_mode.h` and `weight_gate.h` (MIT). See [CREDITS.md](../../CREDITS.md).
