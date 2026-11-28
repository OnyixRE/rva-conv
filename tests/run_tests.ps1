$ErrorActionPreference = "Stop"
Set-Location $PSScriptRoot
python make_fixture.py
if (-not (Test-Path "..\bin\rva-conv.exe")) { & ..\build.bat }
$fail = 0
function Check($cond, $label) {
    if (-not $cond) { Write-Output "FAIL: $label"; $script:fail = 1 } else { Write-Output "ok: $label" }
}
$j = & ..\bin\rva-conv.exe --json fixture.exe --rva 0x1005 | ConvertFrom-Json
Check ($j.ok -and $j.offset -eq 0x405) "rva 0x1005 -> offset 0x405"
Check ($j.section -eq ".text") "section reported"
$j2 = & ..\bin\rva-conv.exe --json fixture.exe --offset 0x400 | ConvertFrom-Json
Check ($j2.rva -eq 0x1000) "offset 0x400 -> rva 0x1000"
Check ($j2.va -eq 0x140001000) "va composed"
$j3 = & ..\bin\rva-conv.exe --json fixture.exe --va 0x140001005 | ConvertFrom-Json
Check ($j3.offset -eq 0x405) "va round-trip"
$j4 = & ..\bin\rva-conv.exe --json fixture.exe --rva 0x7FFFFFFF | ConvertFrom-Json
Check ($null -eq $j4.offset -or $j4.offset -eq $null) "unmapped rva -> null offset"
& ..\bin\rva-conv.exe fixture.exe > $null 2>$null
Check ($LASTEXITCODE -eq 2) "no value flag exit 2"
& ..\bin\rva-conv.exe --json missing.exe --rva 1 2>$null > $null
Check ($LASTEXITCODE -eq 1) "missing file exit 1"
if ($fail) { exit 1 }
Write-Output "all tests passed"
