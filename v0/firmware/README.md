# Firmware

One program for the ESP32-S3. It talks to the servo drive over RS485, keeps the motor enabled with a stream of pulses, and serves the
phone page over its own Wi-Fi. Setup is in [firmware-setup](../../docs/firmware-setup.md).

**State:** it compiles for the ESP32-S3 with Arduino core 2.0.17, and passes its tests against a simulated drive. It has never run on a
board or moved a motor.

## Modes

The weight you set is the base weight. "Extra" goes from 0 to 100%, and the total never passes the 100 kg limit.

| Mode | 40 kg with 25% |
|---|---|
| Constant | 40 kg all the way |
| Eccentric | 40 kg out, 50 kg on the way back, from the first rep |
| Chain | 40 kg at the bottom, rising evenly to 50 kg at the top |
| Band | The same, with most of the rise near the top |
| Reverse chain | 40 kg at the bottom, falling evenly to 30 kg at the top. It never goes below a fifth of the set weight |
| Rowing | A simulated flywheel, with gear and drag |
| Custom curve | With points of 100, 110, 120, 110 and 90%, the load goes from 40 through 44, 48 and 44 to 36 kg |
| Damper | From 4 kg at rest or on return to 22 kg at 0.5 m/s and 40 kg at 1 m/s or faster outward |

Chain, band, reverse chain and custom curves need to know your range. **The first rep has the plain weight and measures it**; the effect then fades in and
follows you if your range changes. It works wherever you stand, also if you walk out after pressing start.

## Phone controls

Select **Custom curve** or **Damper** on the phone. The touch screen identifies the active mode and keeps its
weight and STOP controls. Its six original start options are unchanged.

For a custom curve, enter five whole percentages from 20 to 200 at the bottom, quarter, midpoint, three-quarter
point and top of the measured range. The controller interpolates between them in both directions. The heat check
includes both the learning weight and the highest point. Commissioning limits, ramp rates, thermal limits,
release protection and the end-of-travel guard still apply to both new modes. The graph shows the requested curve.

Open **Exercise profiles** to save a named configuration in this browser. Saving under the same name replaces
that entry. Loading restores weight, mode, intensity, rep limit, rowing settings and curve points while idle.
It never starts a set. Profiles stay on this device and can be lost when browser data is cleared.

## Rep analysis and assistance simulator

Open the analysis panel on the phone for the latest 32 completed strength reps. The controller retains them in
RAM until another set starts or power is lost, including while the phone disconnects. Peak watts use commanded
force times outward speed. Speed loss compares each peak with the fastest outward speed so far in that set.
It can reflect a change in technique or load as well as fatigue. Walking out before a rep can affect the first peak.

**Simulate assistance** works with Constant mode. It changes only the phone display. It cannot catch a load.
After the first rep, moving out at least 10 cm and slowing below 0.1 m/s for over 0.4 seconds reduces the
simulated load by 10% of the selected weight per second. It resets on return. The **Next kg** column separately
projects a reduction of one percentage point per point of speed loss above 15%. Both reductions stop at 25%.
These thresholds are experimental. A deliberate pause can look like a stall.

## Rest before heavy sets

After a restart the controller assumes the motor has used its full overload allowance. On builds that support heavy sets,
the phone and touch screen estimate how much rest remains before the controller allows them again. This starts at about
2 minutes 36 seconds with no load. Lighter sets are still available after finding zero. Exercise can slow cooling or
increase the estimate. Cooling requires fresh torque readings. The estimate uses the [thermal model](../../docs/mechanics.md#thermal-model).

## Drive communication faults

During a set or while STOP eases the pull off, a missing or CRC-damaged reply to a nonzero torque write gets one
retry in the next available bus slot. The controller checks the current command first and can reduce the retry to zero.
Two missing replies trip the fault about 44 ms after the first write in simulation, adding 23 ms to fault detection.
This is not a measurement of motor shutdown time. A drive rejection, failed reel-limit write or failed torque write
during homing still stops the enable pulses on the first failure. The pull can disappear abruptly as the enable circuit drops out.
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
Peak kilograms are commanded resistance, not a measured force. Watts report peak rowing power or peak estimated outward power across completed strength reps. The overload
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
| `include/rep_counter.h`, `include/rep_stats.h` | Counts reps from any starting position, and measures their range |
| `include/history.h`, `include/log_store.h` | Event collection, CSV and idle storage |
| `include/web_page.h` | The phone page |
| `include/screen_link.h` | The text lines between the machine and its [screen](../display/); both programs use this file |
| `include/screen_bridge.h` | Turns those lines into commands and status |
| `test/` | Tests that run on a computer |

```sh
./test/run.sh   # tests, needs g++ or clang++
node test/test_phone.js  # phone settings, profiles, analytics, simulated assistance and history export
pio run         # build, after you have made include/secrets.h
```

GPL-3.0-only, except `row_mode.h` and `weight_gate.h` (MIT). See [CREDITS.md](../../CREDITS.md).
