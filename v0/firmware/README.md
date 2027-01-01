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

## Drive communication faults

During a set or homing, a failed torque or reel-limit write stops the enable pulses on the first failure.
This also applies while STOP is easing the pull off. The pull can disappear abruptly as the enable circuit drops out.
The firmware retries zero torque and, if needed, restores the reel limit. Clearing the fault requires acknowledgement
of those writes and an idle drive. Find zero again before starting another set.

The speed and torque feedback share one read. If that read goes stale for more than 150 ms, the controller
blocks starting or trips a running set even if position and other readings keep arriving.

## Sets and faults

Open **Sets and faults** on the phone. Refresh for new entries and use **Save CSV** to download a copy.
The controller keeps the last 32 records across both interfaces. A set ends when it leaves running state.
A fault ending a set appears on that same row. Faults outside a set have mode `idle`. Homing alone,
refused commands and transient status messages are excluded. Anyone connected to the machine Wi-Fi
can read this shared log. It has no user identities or cloud synchronization.

IDs give recording order. End times count milliseconds since that boot and wrap after about 49.7 days.
Peak kilograms are commanded resistance, not a measured force. Watts apply to rowing. The overload
estimate, drive temperature and cumulative bus errors are taken at the event.

An idle worker saves one record per NVS slot. Flash writes wait for enable pulses to stop for at least
400 ms and for the drive to stop reporting running. A disconnect can delay this. Power loss before
saving can lose recent records. Export if a storage error appears. Storage has not been tested on hardware.

## Files and tests

| File | What |
|---|---|
| `src/main.cpp` | Pins, Wi-Fi, web page, and the control task that runs 1000 times a second |
| `include/machine.h` | The machine: start-up checks, sets, faults, motor heat |
| `include/machine_config.h` | Everything you change for your build |
| `include/control_core.h` | Force control and its limits, from Joulvo Open, with changes |
| `include/a6_drive.h`, `modbus_rtu.h` | The servo drive's registers and protocol |
| `include/row_mode.h`, `weight_gate.h` | Rowing, and easing into the weight, from Open Workout System |
| `include/rep_counter.h` | Counts reps from any starting position, and measures their range |
| `include/history.h`, `include/log_store.h` | Event collection, CSV and idle storage |
| `include/web_page.h` | The phone page |
| `include/screen_link.h` | The text lines between the machine and its [screen](../display/); both programs use this file |
| `include/screen_bridge.h` | Turns those lines into commands and status |
| `test/` | Tests that run on a computer |

```sh
./test/run.sh   # tests, needs g++ or clang++
node test/test_phone.js  # phone status and history export
pio run         # build, after you have made include/secrets.h
```

GPL-3.0-only, except `row_mode.h` and `weight_gate.h` (MIT). See [CREDITS.md](../../CREDITS.md).
