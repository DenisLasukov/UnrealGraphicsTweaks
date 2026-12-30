<#
.SYNOPSIS
	Reports the state of UnrealGraphicsTweaks engine patches.
.DESCRIPTION
	For every manifest file: pristine / patched / modified / missing (by SHA-256).
	For every patch file: applies cleanly / already applied / broken.
	Exit code 0 = consistent state (nothing applied, or fully applied),
	1 = partial application or broken patch.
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

# Continue: native git stderr must not surface as PowerShell error records.
$ErrorActionPreference = "Continue"

$engine = Get-UgtEnginePath $EnginePath
$patchDir = Get-UgtPatchDir $Version
$manifest = Get-UgtManifest $Version

if (-not (Test-Path $engine)) { throw "engine path not found: $engine" }

Write-Host "Engine:  $engine"
Write-Host "PatchDir: $patchDir"
Write-Host ""

# --- File states (informational). ---
Write-Host "Files:"
foreach ($file in $manifest.files) {
	$full = Resolve-UgtEngineRelativePath $engine $file.path
	$hash = Get-UgtFileHash $full
	if ($null -eq $hash) {
		$state = "missing"
	}
	elseif ($hash -eq $file.pristineSha256) {
		$state = "pristine"
	}
	elseif ($null -ne $file.patchedSha256 -and $hash -eq $file.patchedSha256) {
		$state = "patched"
	}
	else {
		$state = "modified"
	}
	Write-Host ("  {0,-8} {1}" -f $state, $file.path)
}
Write-Host ""

# --- Patch states. ---
$patches = @(Get-ChildItem $patchDir -Filter *.patch -ErrorAction SilentlyContinue | Sort-Object Name)
$cleanCount = 0
$appliedCount = 0
$brokenCount = 0

if ($patches.Count -eq 0) {
	Write-Host "Patches: (none)"
}
else {
	Write-Host "Patches:"
	foreach ($patch in $patches) {
		git -C $engine -c core.autocrlf=false apply -p1 --check $patch.FullName 2>$null
		$appliesClean = ($LASTEXITCODE -eq 0)
		$alreadyApplied = $false
		if (-not $appliesClean) {
			git -C $engine -c core.autocrlf=false apply -p1 -R --check $patch.FullName 2>$null
			$alreadyApplied = ($LASTEXITCODE -eq 0)
		}
		if ($appliesClean) {
			$state = "applies cleanly"
			$cleanCount++
		}
		elseif ($alreadyApplied) {
			$state = "already applied"
			$appliedCount++
		}
		else {
			$state = "BROKEN"
			$brokenCount++
		}
		Write-Host ("  {0,-18} {1}" -f $state, $patch.Name)
	}
}

Write-Host ""
if ($brokenCount -gt 0) {
	Write-Host "State: INCONSISTENT (broken patch)"
	exit 1
}
elseif ($appliedCount -gt 0 -and $cleanCount -gt 0) {
	Write-Host "State: INCONSISTENT (partial application: some patches applied, some not)"
	exit 1
}
else {
	Write-Host "State: consistent"
	exit 0
}