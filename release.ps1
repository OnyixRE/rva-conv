$ErrorActionPreference = "Stop"
$Name = "rva-conv"
$Version = "v0.1.0"

if (-not (Test-Path "bin\$Name.exe")) { & .\build.bat }
if (-not (Test-Path "dist")) { New-Item -ItemType Directory dist | Out-Null }

$Stage = "dist\$Name"
if (Test-Path $Stage) { Remove-Item -Recurse -Force $Stage }
New-Item -ItemType Directory "$Stage\bin" | Out-Null

Copy-Item "bin\$Name.exe" "$Stage\bin\"
Copy-Item "README.md", "LICENSE", "CONVENTIONS.md" $Stage
Compress-Archive -Force -Path "$Stage\*" -DestinationPath "dist\$Name-$Version-win64.zip"
Write-Output "dist\$Name-$Version-win64.zip"
