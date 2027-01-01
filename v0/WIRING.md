# Wiring

**Mains voltage and about 325 V DC inside the drive. It stays charged after switch-off: wait the 10 minutes the drive manual asks for. Have the mains side done or checked by an electrician.** Earth the drive, motor, enclosure and metal frame.

Check every terminal number against the manual that came with *your* drive.

## Data: ESP32 to drive

| ESP32-S3 | RS485 module | Drive CN3 (RJ45) |
|---|---|---|
| 3V3, GND | VCC, GND | pin 8 = GND (from the DIY project's wiring; check) |
| GPIO17 (TX) | TXD / DI | |
| GPIO18 (RX) | RXD / RO | |
| | A+ | pin 4 = RS485+ |
| | B- | pin 5 = RS485- |

115200 baud, 8N1, station 1: the drive's factory settings.

## Screen

Waveshare ESP32-S3-Touch-LCD-2.8, by its 12-pin connector:

| ESP32-S3 (machine) | Screen |
|---|---|
| 5V | VBUS |
| GND | GND |
| GPIO15 (TX) | RXD (GPIO44) |
| GPIO16 (RX) | TXD (GPIO43) |

- The screen draws its power from the same 5 V supply: use one that gives 1 A or more.
- **Unplug this cable before you plug USB into the screen**, so that two supplies never meet.
- Without a screen, leave the two pins open.
- If the screen fails or its cable breaks, a running set carries on and ends when the rope is home, like a phone that drops off Wi-Fi. The emergency stop does not depend on it.

## Enable: the part that makes it safe

The drive has no "stop if the controller goes quiet" setting, and would hold its last torque. So the motor may run only while the control loop keeps toggling GPIO5.

```text
GPIO5 --||-- 1uF --+--|>|--+------+------ gate   AO3400-class MOSFET
                   |       |      |       drain --> E-stop contact A (NC) --> CN1 pin 33 (DI5, S-ON)
                  ---     1uF    47k      source --> CN1 pin 14 (COM-)
                  /_\      |      |
                   |       |      |
ESP32 GND ---------+-------+------+------ also to CN1 pin 14 (COM-)
      (both diodes BAT85; the lower one points from GND up to the capacitor)

CN1 pin 17 (+24 V from the drive) --> CN1 pin 11 (COM+)
GPIO6 --> E-stop contact B (NC) --> ESP32 GND
```

- Pulses charge the gate. Without them it is off in roughly 30 to 70 ms (calculated; the firmware measures the whole drop-out at every boot and refuses more than 0.3 s).
- A GPIO stuck high or low gives no pulses, so the motor is off.
- Contact A works with no software at all. Contact B only tells the firmware.
- Do not replace this with the Modbus enable trick (register `0x0411`) used in the DIY project. The firmware switches that off at boot.

Use **two** emergency stops: the one on the machine is out of reach once the rope is out, so put a second where you stand. Wire their A contacts in series, and their B contacts in series.

The emergency stop removes motor torque, not mains. The lockable mains switch is for that.

## Braking energy

Pulling the rope **out** makes the motor a generator: 100 kg at 0.5 m/s is about 490 W, and a fast pull can pass 1.5 kW for an instant. Averaged over a set it can be around 200 W before motor losses. The 1 kW drive's built-in resistor is 25 ohm but only 80 W, so above 45 kg fit an external one:

- **40 ohm, 300 W, aluminium-housed, with a thermal switch**, between P+ and C. Remove the jumper between P and D first. Never below 20 ohm.
- Bolt it to metal, away from anything that burns or can be touched: the manual says it passes 120 C.
- Wire its thermal switch in series with E-stop contact B, so the machine ends the set if it overheats.
- The firmware writes these values to the drive at every boot and checks them. Another resistor: change `BRAKE_WATTS` and `BRAKE_OHMS` in `machine_config.h`.

Watch "DC bus" on the phone during the first heavy sets. The firmware trips at 400 V.
