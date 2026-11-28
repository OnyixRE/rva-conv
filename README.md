# rva-conv

RVA / file offset / VA conversion through the PE section table, exact both directions.

## Build

Run `build.bat` from a VS2022 x64 developer prompt, or CMake.

## Usage

```
rva-conv game.exe --rva 0x1A4C20
rva-conv --json game.exe --offset 0x4C20
rva-conv --json game.exe --va 0x140001000
type game.exe | rva-conv - --rva 4096
```

An RVA mapped into a section's raw data converts linearly; header RVAs map 1:1; a virtual tail with no raw bytes reports `unmapped` and the owning section name is printed.

## License

MIT. See `LICENSE`.
