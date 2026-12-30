<#
.SYNOPSIS
	Restores the UE install to its pristine state (removes applied patches).
.DESCRIPTION
	Copies pristine files back from EnginePatches\<version>\.backup, verifies hashes
	against the manifest, and removes the backup folder on success.
	NOTE: this discards any experimental edits made in the engine install - export
	them with Export-Patch.ps1 first if needed.
.PARAMETER EnginePath
	Engine install path (default: C:\Program Files\Epic Games\UE_5.8).
.PARAMETER Version
	Patch set version folder (default: 5.8).
#>
param(
	[string]$EnginePath,
	[string]$Version = "5.8"
)

. "$PSScriptRoot\UGT.Common.ps1"

$ErrorActionPreference = "Stop"

$engine = Get-UgtEnginePath $EnginePath
$patchDir = Get-UgtPatchDir $Version
$manifest = Get-UgtManifest $Version

if (-not (Test-Path $engine)) { throw "engine path not found: $engine" }

$backupDir = Join-Path $patchDir ".backup"
if (-not (Test-Path $backupDir)) {
	throw "no backups in $backupDir - run Apply-EnginePatch.ps1 first"
}

foreach ($file in $manifest.files) {
	$src = Join-Path $backupDir ($file.path -replace '/', '\')
	if (-not (Test-Path $src)) { continue }
	$full = Resolve-UgtEngineRelativePath $engine $file.path
	# Clear the read-only attribute (Epic marks C++ sources read-only in the Launcher install).
	if ((Test-Path $full) -and (Get-Item $full).IsReadOnly) { (Get-Item $full).IsReadOnly = $false }
	Copy-Item $src $full -Force
}

# --- Verify restoration. ---
$notPristine = @()
foreach ($file in $manifest.files) {
	$full = Resolve-UgtEngineRelativePath $engine $file.path
	$hash = Get-UgtFileHash $full
	if ($null -ne $hash -and $hash -ne $file.pristineSha256) { $notPristine += $file.path }
}
if ($notPristine.Count -gt 0) {
	Write-Host "WARNING: after restore these files are still not pristine:"
	$notPristine | ForEach-Object { Write-Host "  $_" }
	Write-Host "Backups kept in $backupDir for manual recovery."
	exit 1
}

Remove-Item $backupDir -Recurse -Force
Write-Host "Engine restored to pristine state (backups removed)."