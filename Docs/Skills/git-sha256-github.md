# git SHA-256 and GitHub (2026-12-30)

## Purpose

When a repository fails to push to GitHub with a hash algorithm error, or when you need to
explicitly choose the hash format at repository creation time.

## Minimum

A GitHub repository can be created in SHA-256 object format (an option at repo creation).
In that case only SHA-256 repositories are accepted by it:

```powershell
git init -b main --object-format=sha256
```

An SHA-1 repository (plain `git init` on this machine defaults to SHA-1) will be rejected
with:

```
fatal: the receiving end does not support this repository's hash algorithm
```

If the repo was already created in the wrong format and nothing was pushed yet — recreate it:

```powershell
Remove-Item -Recurse -Force .git
git init -b main --object-format=sha256
git add -A; git commit -m "..."
git remote add origin <url>
git push -u origin main
```

Checking the actual format (`git rev-parse --object-format` does NOT exist):

```powershell
(git rev-parse HEAD).Length   # 40 = SHA-1, 64 = SHA-256
```

## Gotchas

1. The error message doesn't say which side has which format. First check the local repo's
   hash length, then compare with the remote repo's creation options.
2. In PowerShell 5.1 git writes service messages to stderr, and PS wraps them into
   `NativeCommandError` with exit code 1 even when everything succeeded. The success sign is
   the `* [new branch] ...` line in the output, not the exit code.
3. The hash format is a property of a specific repository, not of the account: old SHA-1 repos
   (e.g. SpaceSurvival) keep pushing to GitHub as usual.
4. `git init --object-format=sha1` after a SHA-256 repo silently changes the format, but if
   the remote repo is SHA-256 the push will still fail: the format must match the remote one,
   not be "the default".

## Links

- Real case 2026-12-30: repo DenisLasukov/UnrealGraphicsTweaks was created with SHA-256;
  two pushes from a local SHA-1 repo failed, the third — from a SHA-256 repo — succeeded.
- Commit `fcb29e7` in `origin/main`.