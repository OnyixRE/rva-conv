@echo off
setlocal
if not defined VCToolsInstallDir if not defined VCINSTALLDIR (
    echo error: run from an x64 Visual Studio developer prompt 1>&2
    exit /b 2
)
if not exist bin mkdir bin
if not exist obj mkdir obj
cl /nologo /W4 /MT /O2 /EHsc /std:c++20 /utf-8 ^
   /Foobj\ /Febin\rva-conv.exe ^
   src\*.cpp
if errorlevel 1 exit /b 1
echo built bin\rva-conv.exe
