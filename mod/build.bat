@echo off
setlocal
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
for /f "usebackq delims=" %%i in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSDIR=%%i"
if not defined VSDIR (echo No Visual Studio C++ tools found. & exit /b 1)
call "%VSDIR%\VC\Auxiliary\Build\vcvars64.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist build\release mkdir build\release
if not exist build\test-unknown mkdir build\test-unknown
if not exist build\test-echo mkdir build\test-echo
if not exist build\release-coop mkdir build\release-coop
if not exist build\release-test mkdir build\release-test
if not exist build\obj mkdir build\obj
if not exist build\obj\echo mkdir build\obj\echo
if not exist build\obj\coop mkdir build\obj\coop
if not exist build\fake mkdir build\fake
set "CFLAGS=/nologo /std:c++17 /O2 /MT /W4 /WX /EHs-c- /GS /guard:cf /Zi /DUNICODE /D_UNICODE"
set "LFLAGS=/link /DLL /NOLOGO /IGNORE:4222 /DYNAMICBASE /NXCOMPAT /GUARD:CF /DEBUG /PDBALTPATH:winhttp.pdb /OPT:REF /OPT:ICF"
cl %CFLAGS% /Fo:build\obj\release.obj /Fd:build\obj\release.pdb src\dllmain.cpp /Fe:build\release\winhttp.dll %LFLAGS% kernel32.lib user32.lib src\evenfall.res || exit /b 1
cl %CFLAGS% /DDS2COOP_PRETEND_UNKNOWN /Fo:build\obj\test.obj /Fd:build\obj\test.pdb src\dllmain.cpp /Fe:build\test-unknown\winhttp.dll %LFLAGS% kernel32.lib || exit /b 1
cl %CFLAGS% /DDS2COOP_ECHO_TEST /MP /FS /Fo:build\obj\echo\ /Fd:build\obj\echo.pdb src\dllmain.cpp src\seat2.cpp src\seat3.cpp /Fe:build\test-echo\winhttp.dll %LFLAGS% kernel32.lib user32.lib src\evenfall.res || exit /b 1
cl %CFLAGS% /Fo:build\obj\hooktest.obj /Fd:build\obj\hooktest.pdb tests\hook_test.cpp /Fe:build\fake\hook_test.exe /link /NOLOGO /GUARD:CF kernel32.lib user32.lib src\evenfall.res || exit /b 1
cl /nologo /O2 /W4 /Fo:build\obj\fake.obj tests\fake_game.c /Fe:build\fake\DS2.exe /link winhttp.lib || exit /b 1
cl %CFLAGS% /DDS2COOP_ECHO_TEST /DDS2COOP_RELEASE /MP /FS /Fo:build\obj\coop\ /Fd:build\obj\coop.pdb src\dllmain.cpp src\seat2.cpp src\seat3.cpp /Fe:build\release-coop\winhttp.dll %LFLAGS% kernel32.lib user32.lib src\evenfall.res || exit /b 1
cl %CFLAGS% /DDS2COOP_RELEASE /Fo:build\obj\cooptest.obj /Fd:build\obj\cooptest.pdb tests\hook_test.cpp /Fe:build\release-test\hook_test.exe /link /NOLOGO /GUARD:CF kernel32.lib user32.lib src\evenfall.res || exit /b 1
copy /y build\fake\DS2.exe build\fake\other.exe >nul
echo BUILD OK
