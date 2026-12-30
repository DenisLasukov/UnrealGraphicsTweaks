<#
.SYNOPSIS
	Applies UnrealGraphicsTweaks engine patches to a UE install.
.DESCRIPTION
	Verifies the engine version and that target files are pristine, backs up pristine
	files to EnginePatches\<version>\.backup, then applies all *.patch files in name
	order. On failure, restores backups and aborts.
.PARAMETER EnginePath
	Engine install path (default: C:\Program Files\Epic Games\UE_5.8).
.PARAMETER Version
	Patch set version folder (default: 5.8).
.EXAMPLE
	.\Scripts\Apply-EnginePatch.ps1
	.\Scripts\Apply-EnginePatch.ps1 -EnginePath "D:\UE\UE_5.8" -Version 5.8
#>
param(
	[string]$EnginePath,
	[string]$Version = "5.8"
)

. "$PSScriptRoot\UGT.Common.ps1"

# Continue: native git stderr must not surface as PowerShell error records;
# all fatal paths are checked explicitly below.
$ErrorActionPreference = "Continue"

$engine = Get-UgtEnginePath $EnginePath
$patchDir = Get-UgtPatchDir $Version
$manifest = Get-UgtManifest $Version

if (-not (Test-Path $engine)) { throw "engine path not found: $engine" }
if (-not (Test-UgtEngineVersionMatch $engine $manifest)) { exit 1 }

$patches = @(Get-ChildItem $patchDir -Filter *.patch -ErrorAction SilentlyContinue | Sort-Object Name)
if ($patches.Count -eq 0) {
	Write-Host "No patches for $Version in $patchDir - nothing to do."
	exit 0
}

# --- State check: every present manifest file must be pristine (or already patched). ---
$notPristine = @()
foreach ($file in $manifest.files) {
	$full = Resolve-UgtEngineRelativePath $engine $file.path
	$hash = Get-UgtFileHash $full
	if ($null -ne $hash -and $hash -ne $file.pristineSha256) {
		if ($null -ne $file.patchedSha256 -and $hash -eq $file.patchedSha256) { continue }
		$notPristine += $file.path
	}
}
if ($notPristine.Count -gt 0) {
	Write-Host "ERROR: these engine files are not pristine (patches already applied, or manual edits?):"
	$notPristine | ForEach-Object { Write-Host "  $_" }
	Write-Host "Run Restore-EnginePatch.ps1 first, or fix the files manually."
	exit 1
}

# --- Pre-check each patch: applies cleanly, or is already applied, or is broken. ---
$toApply = @()
foreach ($patch in $patches) {
	git -C $engine -c core.autocrlf=false apply -p1 --check $patch.FullName 2>$null
	if ($LASTEXITCODE -eq 0) {
		$toApply += $patch
		continue
	}
	git -C $engine -c core.autocrlf=false apply -p1 -R --check $patch.FullName 2>$null
	if ($LASTEXITCODE -eq 0) {
		Write-Host "SKIP: $($patch.Name) appears already applied"
		continue
	}
	Write-Host "ERROR: patch $($patch.Name) does not apply cleanly and is not already applied"
	exit 1
}

if ($toApply.Count -eq 0) {
	Write-Host "All patches are already applied - nothing to do."
	exit 0
}

# --- Backup pristine files. ---
$backupDir = Join-Path $patchDir ".backup"
foreach ($file in $manifest.files) {
	$full = Resolve-UgtEngineRelativePath $engine $file.path
	if (-not (Test-Path $full)) { continue }
	$dest = Join-Path $backupDir ($file.path -replace '/', '\')
	New-Item -ItemType Directory -Force (Split-Path $dest) | Out-Null
	Copy-Item $full $dest -Force
}
Write-Host "Backed up pristine files to $backupDir"

# --- Epic's Launcher install marks C++ sources read-only; clear the attribute on all
# --- manifest files so git apply can write. Attributes are NOT restored afterwards
# --- (a patched engine is a working dev engine; see Docs/skills).
foreach ($file in $manifest.files) {
	$full = Resolve-UgtEngineRelativePath $engine $file.path
	if ((Test-Path $full) -and (Get-Item $full).IsReadOnly) {
		(Get-Item $full).IsReadOnly = $false
	}
}

# --- Apply patches in order; on failure restore backups. ---
try {
	foreach ($patch in $toApply) {
		Write-Host "Applying $($patch.Name) ..."
		git -C $engine -c core.autocrlf=false apply -p1 --whitespace=nowarn $patch.FullName
		if ($LASTEXITCODE -ne 0) {
			throw "git apply failed for $($patch.Name) (exit $LASTEXITCODE)"
		}
	}
}
catch {
	Write-Host $_
	Write-Host "Restoring backups..."
	foreach ($file in $manifest.files) {
		$src = Join-Path $backupDir ($file.path -replace '/', '\')
		if (Test-Path $src) {
			$full = Resolve-UgtEngineRelativePath $engine $file.path
			Copy-Item $src $full -Force
		}
	}
	exit 1
}

Write-Host ""
Write-Host "Patches applied. Next steps:"
Write-Host "  - Shader files changed: shaders recompile automatically on the next editor start."
Write-Host "  - C++ files changed: rebuild the engine, e.g.:"
Write-Host "      `"$engine\Engine\Build\BatchFiles\Build.bat`" UnrealEditor Win64 Development"
Write-Host "  Run Verify-EnginePatch.ps1 to check the state."