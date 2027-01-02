# Firmware setup

You need an ESP32-S3-DevKitC-1, a USB cable and [PlatformIO](https://platformio.org).

1. Copy `v0/firmware/include/secrets.h.example` to `secrets.h` in the same folder. Set a Wi-Fi password of 8 characters or more. Git ignores this file.
2. Build and upload:

   ```sh
   cd v0/firmware
   pio run -t upload
   ```

3. Join the machine's Wi-Fi network, `argano`, with your phone and open `http://192.168.4.1`.

A new build is **locked**: the firmware will not run a set. Follow [commissioning](../v0/COMMISSIONING.md) to unlock it in stages.

## Settings

| Setting | File | What |
|---|---|---|
| `COMMISSIONING_STAGE` | `platformio.ini` | 0 locked, 1 = 5 kg, 2 = 20 kg, 3 = 45 kg, 4 = 100 kg |
| `PAYOUT_SIGN` | `platformio.ini` | Which way the motor counts when the rope goes out. You find it in stage 0 |
| `ROPE_TRAVEL_MM` | `platformio.ini` build flag, default 2350 | Trip threshold in mm, 800–2350. Example `-DROPE_TRAVEL_MM=1800`. Verify wraps and overrun before use |
| `SECOND_LAYER_TURNS` | `platformio.ini` build flag, default 0 | Only for the [5 kg test rig](../v0/test-rig/): turns in the second rope layer with the rope home. Refuses to build above stage 1 or beyond the rig rope budget. Pair 9.5 turns with `-DROPE_TRAVEL_MM=2100` or less |
| `GEAR_RATIO`, `DRUM_RADIUS_M` | `include/machine_config.h` | Change these if you change the gearbox or drum |
| `BRAKE_WATTS`, `BRAKE_OHMS` | `include/machine_config.h` | Your external brake resistor |
| `MOTOR_TEMP_FITTED` | `include/machine_config.h` | Set it to `false` if the drive shows no believable motor temperature |

The phone shows current payout and the configured trip together. Crossing the trip faults the controller,
removes resistance and requires another Find zero. It cannot restrain payout. Shorten the trip to account
for actual wraps, calibration error and overrun. Do not use the machine if 800 mm is already too long.

After boot, wait for the overload estimate to fall to 35% or less before requesting heavy settings.
The [history panel](../v0/firmware/README.md#sets-and-faults) is available on the phone.

## The screen

The screen is a second ESP32 with its own program. Flash it over its own USB port, **with the cable to the machine unplugged**:

```sh
cd v0/display
pio run -t upload
```

Then connect it as in [wiring](../v0/WIRING.md#screen). Both programs must come from the same version of this repository: if they do not
match, the screen says so and does nothing else. See [v0/display](../v0/display/).

## Tests

`v0/firmware/test/run.sh` needs only a C++ compiler. It runs the whole control program against a simulated drive, motor and rope,
including a set started from the screen. `v0/display/test/run.sh` tests the screen on its own.
