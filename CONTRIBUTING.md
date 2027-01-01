# Contributing

Argano needs the things that only a real build can show. The most useful contributions now are:

- **Measurements** of the real motor and gearbox, to compare with the maker's drawings.
- **Prices and quotes**, above all for the machined parts.
- **Reviews** by a mechanical or electrical engineer. Say what you checked and how.
- **Results from stage 0** on a table, with the drive's firmware version.
- **Build reports**, including what went wrong.

## Report something

Open an issue. For a build, say which commit you used, which stage you reached and what you measured. If something could hurt someone,
put "safety" in the title.

## Propose a change

1. Open an issue first if the change is large or touches something that carries load or keeps people safe.
2. Run `v0/firmware/test/run.sh` and `v0/display/test/run.sh` if you changed a program. Add a test for a change in behaviour.
3. If you changed the CAD, export the STEP and STL files again in the same pull request.
4. Say what you tested on hardware and what you did not.

Please don't copy files from the [DIY electric cable machine](https://github.com/ChrGri/DIY_ELECTRIC_CABLE_MACHINE). Its licence does not
allow that here.

Contributions come under the licences in [LICENSE.md](LICENSE.md).
