<#
.SYNOPSIS
	Regenerates a patch file from the current state of the engine install.
.DESCRIPTION
	Diffs the pristine backups (EnginePatches\<version>\.backup, created by Apply)
	against the current engine files and writes a git-applicable patch to
	EnginePatches\<version>\<Name>.patch. Use after editing engine files with
	patches applied, to capture the changes as a patch.
	The manifest is NOT updated automatically - curate the patch (split/rename) and
	set patchedSha256 values in manifest.json before committing.
.PARAMETER EnginePath
	Engine install path (default: C:\Program Files\Epic Games\UE_5.8).
.PARAMETER Version
	Patch set version folder (default: 5.8).
.PARAMETER Name
	Output patch file name without extension (required).
#>
param(
	[string]$EnginePath,
	[string]$Version = "5.8",
	[Parameter(Mandatory = $true)]
	[string]$Name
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

# --- Build a scratch git repo: commit pristine state, overlay current files, diff. ---
$scratch = Join-Path $env:TEMP ("ugt-export-" + [guid]::NewGuid().ToString("N").Substring(0, 8))
New-Item -ItemType Directory -Force $scratch | Out-Null

try {
	Push-Location $scratch
	git init -q
	git config user.name "UnrealGraphicsTweaks Export"
	git config user.email "ugt@export.local"
	git config core.autocrlf false

	foreach ($file in $manifest.files) {
		$src = Join-Path $backupDir ($file.path -replace '/', '\')
		if (-not (Test-Path $src)) { continue }
		$dest = Join-Path $scratch ($file.path -replace '/', '\')
		New-Item -ItemType Directory -Force (Split-Path $dest) | Out-Null
		Copy-Item $src $dest -Force
	}
	git add -A
	git commit -q -m "pristine"

	foreach ($file in $manifest.files) {
		$dest = Join-Path $scratch ($file.path -replace '/', '\')
		$full = Resolve-UgtEngineRelativePath $engine $file.path
		if (Test-Path $full) {
			Copy-Item $full $dest -Force
		}
		elseif (Test-Path $dest) {
			Remove-Item $dest -Force
		}
	}

	$outFile = Join-Path $patchDir "$Name.patch"
	git diff --output=$outFile
	git diff --stat
	Write-Host ""
	Write-Host "Exported $outFile"
	Write-Host "Reminder: curate/split the patch and update manifest.json (patchedSha256) before committing."
}
finally {
	Pop-Location
	Remove-Item $scratch -Recurse -Force
}