# Reverse engineering workflow

Back to [AGENTS.md](../../AGENTS.md).

## Ghidra projects

- App: `tools/ghidra/projects/dso510.gpr`, program
  `firmware/stock/APP_DSO-510_V2.0.5_250114.bin`, base **0x08007000**.
- Bootloader: `firmware/dumps/bootloader.bin`, base **0x08000000**.  Import into
  a separate project (e.g. `/tmp/ghidra-boot`).

Scripts in `tools/ghidra/scripts/`:

- `DecompileAt.java <addr...>`
- `ListFuncs.java`
- `NameSymbols.java`
- `AnnotateVectors.java`

```sh
ghidra-analyzeHeadless "$PWD/tools/ghidra/projects" dso510 \
  -process APP_DSO-510_V2.0.5_250114.bin -noanalysis \
  -scriptPath "$PWD/tools/ghidra/scripts" \
  -postScript DecompileAt.java 0x080290f8
```

## Notes

- `docs/notes/peripheral-layout.md` - recovered hardware map.
- `docs/notes/peripheral-access.txt` - SVD-annotated register-access list.
- `docs/notes/trigger.md` - stock trigger path (TMR12/EXINT0).
- `docs/REVERSE_ENGINEERING.md` - top-level RE/build report.
