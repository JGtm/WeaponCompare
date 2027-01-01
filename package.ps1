# Builds the mod and makes release\Weapon-Vehicle-Compare-<version>.zip. Installs nothing. -NoBuild: the plugin already built and checked.
param([switch]$NoBuild)
$ErrorActionPreference = 'Stop'
$source = Get-Content "$PSScriptRoot\src\weapon_compare.cpp" -Raw
if ($source -notmatch 'say\("Weapon & Vehicle Compare (\d+\.\d+\.\d+) loaded, mode') { throw 'Version not found in the source' }
$name = "Weapon-Vehicle-Compare-$($Matches[1])"
if (-not $NoBuild) { & "$PSScriptRoot\src\build.bat"; if ($LASTEXITCODE) { throw 'Build failed' } }
$release = "$PSScriptRoot\release"; $dir = "$release\$name"
if (Test-Path $dir) { Remove-Item -Recurse -Force $dir }
New-Item -ItemType Directory -Force "$dir\plugins", "$dir\scripts" | Out-Null
Copy-Item "$PSScriptRoot\src\weapon_compare.asi" "$dir\plugins"
Copy-Item "$PSScriptRoot\scripts\weapon_compare.luau" "$dir\scripts"
Copy-Item "$PSScriptRoot\README.md", "$PSScriptRoot\README.fr.md", "$PSScriptRoot\LICENSE", "$PSScriptRoot\THIRD-PARTY.txt" $dir
# Not Compress-Archive: it writes paths with "\", which some tools do not unpack into folders.
if (Test-Path "$release\$name.zip") { Remove-Item -Force "$release\$name.zip" }
& "$env:SystemRoot\System32\tar.exe" -a -c -f "$release\$name.zip" -C $dir plugins scripts README.md README.fr.md LICENSE THIRD-PARTY.txt
if ($LASTEXITCODE) { throw 'Zip failed' }
Get-FileHash "$release\$name.zip" -Algorithm SHA256 | Select-Object Hash, Path | Format-List
