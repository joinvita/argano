# Credits

Argano exists because three people or teams published their work.

| Project | What Argano uses | Licence |
|---|---|---|
| [Joulvo Open](https://github.com/TrentIndeed/Joulvo-Open) by Trent ([@TrentIndeed](https://github.com/TrentIndeed)) | `v0/firmware/include/control_core.h`, from commit `53092da`. The changes are listed at the top of the file. The way this repository is organised also follows Joulvo Open | GPL-3.0 |
| [Open Workout System](https://github.com/openworkoutsystem/digital_weight_device) by Lunar Mass | The rowing model (`row_mode.h`) and the idea of easing into a heavier weight (`weight_gate.h`), from commit `b646225` | MIT |
| [DIY electric cable machine](https://github.com/ChrGri/DIY_ELECTRIC_CABLE_MACHINE) by ChrGri | The idea of driving an industrial servo from an ESP32, and the wiring facts noted in [v0/WIRING.md](v0/WIRING.md) | No files used |

The screen's letters come from [Inter](https://github.com/rsms/inter) by the Inter Project Authors (OFL-1.1). The screen board's pins and
touch registers were learned from Waveshare's and ESPHome's public files and from measurements in
[deskside-fc](https://github.com/5h4rk-lab/deskside-fc). No code from them is included.

ChrGri's project is under CC BY-NC-SA 4.0, which does not allow commercial use and cannot be combined with GPL code. None of its
code, models or pictures are included here. ChrGri deserves the credit for proving that route.

"Joulvo" and "Joulvo Open" are their maker's reserved names. Argano is not a Joulvo product, and its maker has not checked or
endorsed it. Do not use those names for a machine built from this design.
