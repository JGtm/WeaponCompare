# Builds the mod and makes release\Weapon-Compare-<version>.zip. Installs nothing.
$ErrorActionPreference = 'Stop'
$source = Get-Content "$PSScriptRoot\src\weapon_compare.cpp" -Raw
if ($source -notmatch 'say\("Weapon Compare (\d+\.\d+\.\d+) loaded, mode') { throw 'Version not found in the source' }
$name = "Weapon-Compare-$($Matches[1])"
& "$PSScriptRoot\src\build.bat"
if ($LASTEXITCODE) { throw 'Build failed' }
$release = "$PSScriptRoot\release"; $dir = "$release\$name"
if (Test-Path $dir) { Remove-Item -Recurse -Force $dir }
New-Item -ItemType Directory -Force "$dir\plugins", "$dir\scripts" | Out-Null
Copy-Item "$PSScriptRoot\src\weapon_compare.asi" "$dir\plugins"
Copy-Item "$PSScriptRoot\scripts\weapon_compare.luau" "$dir\scripts"
Copy-Item "$PSScriptRoot\README.md", "$PSScriptRoot\README.fr.md", "$PSScriptRoot\LICENSE", "$PSScriptRoot\THIRD-PARTY.txt" $dir
Compress-Archive -Path "$dir\*" -DestinationPath "$release\$name.zip" -Force
Get-FileHash "$release\$name.zip" -Algorithm SHA256 | Select-Object Hash, Path | Format-List
