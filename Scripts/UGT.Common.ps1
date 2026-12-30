# Shared helpers for the UnrealGraphicsTweaks engine patch scripts.
# Dot-source from other scripts: . "$PSScriptRoot\UGT.Common.ps1"

$script:UgtDefaultEnginePath = "C:\Program Files\Epic Games\UE_5.8"

function Get-UgtRepoRoot {
	return (Get-Item $PSScriptRoot).Parent.FullName
}

function Get-UgtEnginePath {
	param([string]$Override)
	if ($Override) { return $Override }
	return $script:UgtDefaultEnginePath
}

function Get-UgtPatchDir {
	param([string]$Version)
	return (Join-Path (Get-UgtRepoRoot) "EnginePatches\$Version")
}

function Get-UgtManifest {
	param([string]$Version)
	$path = Join-Path (Get-UgtPatchDir $Version) "manifest.json"
	if (-not (Test-Path $path)) { throw "manifest not found: $path" }
	return (ConvertFrom-Json (Get-Content $path -Raw))
}

function Get-UgtFileHash {
	param([string]$Path)
	if (-not (Test-Path $Path)) { return $null }
	return (Get-FileHash $Path -Algorithm SHA256).Hash
}

function Get-UgtEngineVersion {
	param([string]$EnginePath)
	$versionFile = Join-Path $EnginePath "Engine\Binaries\Win64\UnrealEditor.version"
	if (-not (Test-Path $versionFile)) { return $null }
	return (ConvertFrom-Json (Get-Content $versionFile -Raw))
}

function Test-UgtEngineVersionMatch {
	param([string]$EnginePath, $Manifest)
	$v = Get-UgtEngineVersion $EnginePath
	if (-not $v) {
		Write-Host "WARNING: version file not found; skipping version check"
		return $true
	}
	$expected = $Manifest.engineVersion.Split('.')
	$actual = "{0}.{1}.{2}" -f $v.MajorVersion, $v.MinorVersion, $v.PatchVersion
	if ([int]$v.MajorVersion -ne [int]$expected[0] -or [int]$v.MinorVersion -ne [int]$expected[1]) {
		Write-Host "ERROR: engine version $actual does not match manifest $($Manifest.engineVersion) (major/minor must match)"
		return $false
	}
	if ($actual -ne $Manifest.engineVersion) {
		Write-Host "WARNING: engine version $actual differs from manifest $($Manifest.engineVersion) at patch level; patches may still apply"
	}
	return $true
}

function Resolve-UgtEngineRelativePath {
	param([string]$EnginePath, [string]$RelPath)
	return (Join-Path $EnginePath ($RelPath -replace '/', '\'))
}