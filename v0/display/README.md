# Screen

The program for the touch screen on the front: a **Waveshare ESP32-S3-Touch-LCD-2.8**, which has its own ESP32. It can control sets alongside the phone. The phone provides history and CSV export.

**State:** it compiles for the ESP32-S3 with Arduino core 2.0.17 and passes its tests on a computer. It has never run on the real screen.

![Six pages of the screen](../../docs/img/screen.webp)

| To do this | Do that |
|---|---|
| Change the weight | Swipe up or down on the number, or tap or hold - and +. This also works during a set |
| Use a preset | Tap it. Hold it to store the weight shown |
| Change the kind of resistance | Tap the top left button |
| Set a rep limit, the extra % or the drag, or turn the picture upside down | Tap the top right button |
| Find zero, start, or clear a fault | Hold the white button for 0.7 s |
| Stop | Touch STOP. It acts at once |

- **The screen decides nothing about the motor.** It sends requests over a cable, and the machine checks each one like a request from the phone. If the screen crashes, the motor control does not notice.
- **STOP on the screen is not an emergency stop.** It needs two working programs and a cable. The red button needs none of them.
- A missed touch sample cancels the gesture. Lift and press again. A valid STOP remains available immediately.
- After a power cut it wakes up at 20 kg or less.
- It dims after 2 minutes without a touch. The first touch then only wakes it.

| File | What |
|---|---|
| `src/main.cpp` | Ties the parts together, and stores your settings |
| `include/ui.h` | The pages, and what a touch does |
| `include/canvas.h`, `font_data.h` | Drawing and letters |
| `include/board.h`, `include/touch.h` | Panel, board setup and touch register transactions |
| `../firmware/include/screen_link.h` | The text lines on the cable |
| `tools/make_font.py` | Makes `font_data.h` from the Inter typeface |

```sh
./test/run.sh            # tests, needs g++ or clang++
./test/run.sh pictures   # the same, and saves every page as a picture in an existing folder
pio run -t upload        # build and flash, with the cable to the machine unplugged
```

GPL-3.0-only, except `font_data.h` (OFL-1.1). See [CREDITS.md](../../CREDITS.md).
