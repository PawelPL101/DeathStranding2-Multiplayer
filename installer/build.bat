@echo off
setlocal
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
for /f "usebackq delims=" %%i in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSDIR=%%i"
if not defined VSDIR (echo No Visual Studio C++ tools found. & exit /b 1)
call "%VSDIR%\VC\Auxiliary\Build\vcvars64.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist build mkdir build
if not exist build\obj mkdir build\obj
set CFLAGS=/nologo /std:c++20 /O2 /MT /EHsc /W4 /WX /DUNICODE /D_UNICODE /DWIN32_LEAN_AND_MEAN /DNOMINMAX /utf-8
if "%1"=="test" goto :test
if "%1"=="preview" goto :preview
if "%1"=="hooks" goto :hooks
if "%1"=="exe" goto :exe
if "%1"=="imports" goto :imports
echo Usage: build.bat test ^| preview ^| hooks ^| exe ^| imports
exit /b 1

:test
cl %CFLAGS% /Fo:build\obj\setup_test.obj tests\setup_test.cpp /Fe:build\setup_test.exe /link /NOLOGO iphlpapi.lib shell32.lib ole32.lib advapi32.lib user32.lib || exit /b 1
exit /b 0

:preview
cl %CFLAGS% /DSETUP_PREVIEW /Fo:build\obj\setup_preview.obj src\setup_main.cpp /Fe:build\setup_preview.exe /link /NOLOGO /SUBSYSTEM:CONSOLE d2d1.lib dwrite.lib windowscodecs.lib iphlpapi.lib shell32.lib ole32.lib advapi32.lib user32.lib gdi32.lib dwmapi.lib || exit /b 1
exit /b 0

:hooks
rc /nologo /fo build\obj\setup_hooks.res /i build res\setup.rc || exit /b 1
cl %CFLAGS% /DSETUP_TEST_HOOKS /Fo:build\obj\setup_hooks.obj src\setup_main.cpp build\obj\setup_hooks.res /Fe:build\setup_hooks.exe /link /NOLOGO /SUBSYSTEM:WINDOWS /MANIFEST:NO d2d1.lib dwrite.lib iphlpapi.lib shell32.lib ole32.lib advapi32.lib user32.lib gdi32.lib dwmapi.lib || exit /b 1
exit /b 0

:exe
rc /nologo /fo build\obj\setup.res /i build res\setup.rc || exit /b 1
cl %CFLAGS% /Fo:build\obj\setup.obj src\setup_main.cpp build\obj\setup.res /Fe:build\DS2-Coop-Setup.exe /link /NOLOGO /SUBSYSTEM:WINDOWS /MANIFEST:NO /GUARD:CF /DYNAMICBASE /NXCOMPAT /HIGHENTROPYVA d2d1.lib dwrite.lib iphlpapi.lib shell32.lib ole32.lib advapi32.lib user32.lib gdi32.lib dwmapi.lib || exit /b 1
exit /b 0

:imports
dumpbin /nologo /imports build\DS2-Coop-Setup.exe || exit /b 1
exit /b 0
