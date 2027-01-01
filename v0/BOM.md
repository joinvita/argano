# Parts list

About **€1,070** in total. Two prices come from the maker's shops and the rest are estimates, so get quotes before you decide. The same
list as a table for a spreadsheet: [bom.csv](bom.csv).

## Drive: about €310

| Part | Qty | € | Price from | Notes |
|---|---:|---:|---|---|
| StepperOnline A6-RS1000H2A1-M17 kit (1 kW; motor + drive + cables) | 1 | 165 | StepperOnline UK 116.25 GBP; converted with room for VAT and delivery | Needs 200-240 V single phase. Kit WITHOUT brake |
| Gearbox StepperOnline AEP90-G5-D19 (5:1; 90 mm; 19 mm input) | 1 | 115 | 98 USD on the maker's page; converted with room for VAT and delivery | Max permissible torque 75 Nm; radial load 2985 N. Check pilot and bolt circle on its drawing |
| External brake resistor 40 ohm 300 W with thermal switch | 1 | 30 | estimate | Needed above 45 kg. See [WIRING.md](WIRING.md) |

## Control: about €63

| Part | Qty | € | Price from | Notes |
|---|---:|---:|---|---|
| ESP32-S3-DevKitC-1 (or copy) | 1 | 10 | estimate |  |
| RS485 module for 3.3 V with automatic direction | 1 | 6 | estimate |  |
| RJ45 patch cable to cut | 1 | 4 | estimate | Drive port CN3 |
| CN1 plug for the drive with solder cups or a breakout | 1 | 15 | estimate | For the enable input DI5 |
| Enable pump parts: AO3400-class MOSFET; 2 x BAT85; 2 x 1 uF; 47k | 1 | 3 | estimate | See [WIRING.md](WIRING.md) |
| Waveshare ESP32-S3-Touch-LCD-2.8 (touch display with its own ESP32); 4-wire cable | 1 | 25 | 19 to 20 USD at the maker; converted with room for VAT and delivery | Not the 2.8B or 2.8C: they have another display. Optional: without it you use the phone |

## Safety: about €105

| Part | Qty | € | Price from | Notes |
|---|---:|---:|---|---|
| Emergency stop mushroom with 2 normally-closed contacts | 2 | 24 | estimate | One on the machine and one where you stand; contacts in series |
| Mains: lockable switch; breaker; RCD; cable; glands | 1 | 35 | estimate | RCD type per the drive manual and your electrician |
| Mains EMI filter | 1 | 15 | estimate |  |
| Earthed metal enclosure | 1 | 30 | estimate |  |

## Machined: about €455

| Part | Qty | € | Price from | Notes |
|---|---:|---:|---|---|
| Aluminium plates: back; motor; end; front; rack clamp (6061-T6 or 6082-T6) | 1 | 190 | estimate for one-off online CNC; get a quote | Files: [made-parts/](made-parts/) |
| Drum (hard-anodised); drum shaft in 42CrMo4 +QT (quenched and tempered) | 1 | 110 | estimate for one-off online CNC; get a quote | Files: [made-parts/](made-parts/) |
| Rope exit; retaining ring; spacer; 2 rollers; rack pin | 1 | 100 | estimate for one-off online CNC; get a quote | Files: [made-parts/](made-parts/) |
| Bronze drum nut (CuSn8 or similar); aluminium nut bracket | 1 | 55 | estimate for one-off online CNC; get a quote | Files: [made-parts/](made-parts/) |

## Bearings: about €52

| Part | Qty | € | Price from | Notes |
|---|---:|---:|---|---|
| 6007-2RS; 6203-2RS; 4 x 6000-2RS; 2 x 6812-2RS | 1 | 42 | estimate | Buy a known brand |
| 2 keys 6 x 6 x 171 mm; 2 dowel pins 10 x 60 | 1 | 10 | estimate |  |

## Rope: about €45

| Part | Qty | € | Price from | Notes |
|---|---:|---:|---|---|
| Dyneema/UHMWPE 3 mm x 5 m | 1 | 15 | estimate | Breaking load 10 kN or more |
| Straight bar or handle rated 200 kg+; carabiner; rubber-covered steel-cored stop ball 28 mm | 1 | 30 | estimate | The rubber softens the blow when the handle is let go |

## Covers: about €20

| Part | Qty | € | Price from | Notes |
|---|---:|---:|---|---|
| About 0.8 kg of filament: ASA for the motor cover; PETG for the rest | 1 | 20 | estimate | Needs a 256 mm tall printer |

## Misc: about €25

| Part | Qty | € | Price from | Notes |
|---|---:|---:|---|---|
| Fasteners: 4 x M10x100; 8 x M8; 2 x M6x16; M3; M4; M5; earth stud and cable | 1 | 25 | estimate | Clamp bolts grade 8.8 |

Prices are per line, not per piece. The handle, rope and carabiner must each be rated well above the 100 kg you will pull.
