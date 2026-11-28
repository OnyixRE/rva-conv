# Conventions

Shared with the sibling OnyixRE tools. Deviations are bugs.

## Exit codes
- 0 success
- 1 runtime failure (bad file, IO error) — message on stderr, nothing on stdout
- 2 bad usage (unknown flag, missing argument)

## JSON envelope
`--json` prints one line:
```
{"ok":true,"tool":"<tool-name>",...payload...}
```
On failure: `{"ok":false,"tool":"<tool-name>","error":"<message>"}`.
Schema is stable within a minor version.

## Flags
- Positional path argument, or `-` for stdin.
- `--json` structured output.
- `--help` usage text.

## Platform
Windows 10/11 x86-64, PE files only. Long paths (`\\?\`), spaces and UNC paths
are handled. No admin rights, no registry writes, no installers.

## Siblings
See also: the other repos under https://github.com/OnyixRE — one concern each.
