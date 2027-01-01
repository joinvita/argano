# Commissioning

Nobody has built this machine yet. You would be the first, so go slowly and stop at anything unexpected. Until stage 3 is finished: never stand so that a sudden pull or a sudden loss of pull can hurt you, never put the handle round your neck or body, and keep a second person at the emergency stop.

**Stage 0: locked (as delivered).** The motor cannot pull.
1. Copy `firmware/include/secrets.h.example` to `secrets.h` in the same folder and set a password.
2. Drive powered, **gearbox not yet fitted to the motor**. Build and flash. Join the Wi-Fi network `argano`, open `http://192.168.4.1`.
3. The page must say only "Locked build". During boot the motor is enabled for a moment with zero torque: that is the enable self-test.
4. Press the emergency stop and restart the ESP32: it must now complain that enable never came on.
5. Check that "Motor / drive" shows a believable motor temperature. If the motor register is unsupported, confirm the drive temperature register works on its own. Set `MOTOR_TEMP_FITTED = false` and rebuild. The motor field should show a dash, the drive temperature must still update and the limit is 20 lb (about 9 kg). Stop before any step above that limit. Never disable a fitted sensor to clear a fault.
6. Gearbox and drum fitted, emergency stop pressed. Pull the rope out by hand and watch "Counts". Rising: `PAYOUT_SIGN=1`. Falling: `PAYOUT_SIGN=-1`.

With power isolated verify at least two full wraps at maximum measured payout including overrun.
Set [ROPE_TRAVEL_MM](../docs/firmware-setup.md#settings) accordingly. Prevent overrun independently of software.

**Stage 1: 5 kg.** Set `COMMISSIONING_STAGE=1` and the sign in `firmware/platformio.ini`.
1. Find zero, hand near the stop. The rope must creep **in**. If it goes out, press stop: the sign is wrong.
2. Hang a luggage scale on the handle. Compare 2, 3 and 5 kg, pulling out slowly and letting in slowly.
3. During a pull, press Stop on the phone: it should fade in under half a second. Press the emergency stop: off at once.
4. During a pull, press the ESP32's reset button: off within about 0.1 s.
5. During a pull, unplug the RJ45: off within about 0.3 s.
6. With the screen's cable unplugged, turn off the phone's Wi-Fi during a set: the pull must **stay**, and end once the rope is home.
7. Let go of the handle at 2 and then 5 kg, first 10 cm and then 50 cm from the exit. It must come in slowly and not slam. Stop here if it arrives fast: the drive is not holding the lower speed limit near the exit.
8. With the screen fitted: start, change the weight and press STOP on it. Then unplug its cable during a set: the pull must stay, and end once the rope is home.
9. With an independently restrained fixture at low load, test a shortened travel trip. Verify that exceeding it trips the controller and invalidates zero. Restore the measured setting before continuing.
10. With the machine idle, open Sets and faults on the phone, refresh and export CSV. Check the last set and fault against the test. Allow storage to finish, reboot and check that the records survive.

**Stage 2: 20 kg.** Repeat 2 to 8 at 10 and 20 kg. Inspect the coupling, keys, drum nut and its bracket, rope, drum and frame bolts after each session.

**Stage 3: 45 kg.** Only after several good sessions at stage 2. Repeat again at 30 and 45 kg, watching DC bus, motor load and temperatures.

**Stage 4: 100 kg.** Only with the external brake resistor fitted ([WIRING](WIRING.md)), the rack bolted down, and the rope, drum, exit and rack clamp inspected after stage 3.
After a restart a heavy request should be refused above 35% estimated overload.

1. Before the first pull, load the exit statically to 200 kg with a hoist or a pulley and plates, motor off and the drum mechanically blocked, nobody in line with the rope. Look for movement and cracks.
2. Go up 10 kg per session. Repeat the Stop, emergency stop and let-go checks at 60, 80 and 100 kg, with the handle tied to something and nobody holding it for the emergency-stop check: 100 kg vanishes at once.
3. Check thermal easing only on a restrained test fixture with nobody in the load path. Record the phone’s “Overload used (est.)” reading, motor load, temperatures and time. At 80 kg the model uses about 90 s from 35% heat to easing at constant torque, versus about 20 s at 100 kg. These are model estimates, not permitted hold times. Set independent time and temperature cutoffs with the drive supplier before testing. Stop at the first cutoff, unexpected heating, missing feedback or drive alarm. Verify that easing reduces the pull toward 68 kg. Do not wait indefinitely for the message or repeat a trip without investigating.

At 100 kg a let-go or a failure can injure badly. Never use this machine for a lift where you could be trapped or pulled over, such as a bench press or anything around the neck.
