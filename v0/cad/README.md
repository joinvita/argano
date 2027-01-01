# CAD source

These text files are the source of the 3D model. They are written in Partdown, the format behind Claude's 3D Builds, and need that
tool to rebuild. For any other CAD program, use the STEP files in [assembly/](../assembly/), [made-parts/](../made-parts/) and
[printed-parts/](../printed-parts/).

- `main.asm.txt` puts the machine together and says how it moves.
- `*.part.txt` describe one part each. The sizes you may want to change are the lines that start with `param`.
- `*.test.txt` hold the settings of the three simulated load tests.
- `try_it.tab.txt` is the demo scene.
