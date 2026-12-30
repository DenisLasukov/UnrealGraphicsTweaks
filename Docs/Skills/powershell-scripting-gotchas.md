# PowerShell 5.1 scripting gotchas (2026-12-30)

## Purpose

When writing/maintaining the patch scripts in `Scripts/` (or any PS 5.1 tooling here).

## Minimum

Rules that kept `Scripts/*.ps1` working:

- Use `git -C <dir> ...` instead of `Push-Location`/`Pop-Location` around git calls.
- Set `$ErrorActionPreference = "Continue"` when calling native commands (git) and check
  `$LASTEXITCODE` explicitly; redirect their stderr with `2>$null`.
- Never `exit` inside a `try` block that has a `catch` — restructure so all `exit` paths
  are outside the `try`, and keep `throw` only where the `catch` must run recovery.
- For deterministic file output bypassing PS pipelines/encodings, use the tool's own
  output flag (e.g. `git diff --output=<file>`), not `| Out-File`.

## Gotchas

1. `exit 1` inside `try` is caught by `catch` (PS implements exit as a catchable
   termination) — the recovery code runs when it should not, often with unset variables
   (`Join-Path ... NULL` cascade).
2. With `$ErrorActionPreference = "Stop"`, a native command writing to stderr produces
   `NativeCommandError` records even with `2>$null` in some cases; with `Continue` the
   redirect suppresses cleanly.
3. Hand-building git patches via PS string concatenation is fragile (context lines with
   tabs/interpolation came out split across lines). Generate patches with git itself
   (the scratch-repo method in `Export-Patch.ps1`), not with string ops.
4. Engine files in the Launcher install are CRLF — patches must keep CRLF content
   (`core.autocrlf=false` on git calls; `git diff`/`git apply` round-trip preserves it;
   verified byte-identical export in testing).
5. PS 5.1 wraps git's stderr progress in `NativeCommandError` with exit code 1 even on
   success — check for the actual success marker in the output (see git-sha256-github.md).

## Links

- `Scripts/Apply-EnginePatch.ps1`, `Scripts/Export-Patch.ps1` — the patterns in action.
- Full cycle test (fake engine + real engine, 2026-12-30): Apply/Verify/Export/Restore,
  byte-identical export, rollback-on-failure verified.