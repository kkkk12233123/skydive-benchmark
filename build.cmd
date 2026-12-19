@echo off
setlocal
cd /d "%~dp0"
if not exist build mkdir build
for /f "tokens=*" %%I in ('"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath') do set "VSTOOLS=%%I"
if not defined VSTOOLS exit /b 1
call "%VSTOOLS%\Common7\Tools\VsDevCmd.bat" -no_logo -arch=amd64 -host_arch=amd64 || exit /b 1
set FLAGS=/nologo /std:c++17 /utf-8 /O2 /MT /EHsc /W4 /DUNICODE /D_UNICODE /D_WIN32_WINNT=0x0A00 /permissive-
rc /nologo /fo build\app.res src\app.rc || exit /b 1
if /i "%1"=="test" (
    cl %FLAGS% tests\tests.cpp build\app.res /Fo:build\tests.obj /Fe:build\tests.exe /link d2d1.lib || exit /b 1
    build\tests.exe || exit /b 1
    node --test tests\report.test.js
    exit /b
)
cl %FLAGS% src\main.cpp build\app.res /Fo:build\main.obj /Fe:PulseLab.exe /link /SUBSYSTEM:WINDOWS /MANIFEST:EMBED /MANIFESTINPUT:src\app.manifest user32.lib gdi32.lib shell32.lib d2d1.lib dwrite.lib d3d11.lib dxgi.lib ole32.lib
exit /b %errorlevel%
