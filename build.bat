@echo off
setlocal
cd /d "%~dp0"

rem ---- set up the MSVC environment if this isn't a dev prompt ------------
if not defined VCToolsInstallDir (
    for /f "usebackq delims=" %%i in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -find VC\Auxiliary\Build\vcvars64.bat`) do call "%%i"
)

cl /nologo /EHsc /std:c++20 /W4 /O2 sorting.cpp
if errorlevel 1 exit /b 1

echo.
echo Build OK: sorting.exe
endlocal
