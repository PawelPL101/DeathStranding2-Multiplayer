@echo off
setlocal
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
for /f "usebackq delims=" %%i in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSDIR=%%i"
call "%VSDIR%\VC\Auxiliary\Build\vcvars64.bat" >nul || exit /b 1
cd /d "%~dp0"
set "O=..\build\obj\hidden"
set "FLAGS=/nologo /std:c++20 /O2 /MT /W3 /EHa /Zi /MP /utf-8 /permissive- /Zc:__cplusplus /DNOMINMAX /DWIN32_LEAN_AND_MEAN /D_CRT_SECURE_NO_WARNINGS /DUNICODE /D_UNICODE /I. /Iminhook\include"
cl %FLAGS% /c /Fd:%O%\hidden.pdb /Fo:%O%\ platform.cpp hidden.cpp || exit /b 1
link /NOLOGO /DLL /IGNORE:4222 /DYNAMICBASE /NXCOMPAT /DEBUG /PDBALTPATH:winhttp.pdb /OPT:REF /OPT:ICF /OUT:..\..\livetest\build\winhttp.dll %O%\dllmain.obj %O%\seat2.obj %O%\seat3.obj %O%\hidden.obj %O%\common.obj %O%\bind.obj %O%\hook.obj %O%\platform.obj %O%\shot.obj %O%\probe.obj %O%\world.obj %O%\crash.obj %O%\buffer.obj %O%\trampoline.obj %O%\hde64.obj %O%\mh_hook.obj ..\src\evenfall.res kernel32.lib user32.lib shell32.lib ole32.lib advapi32.lib bcrypt.lib dbghelp.lib windowscodecs.lib dxguid.lib uuid.lib || exit /b 1
link /NOLOGO /DLL /IGNORE:4222 /DYNAMICBASE /NXCOMPAT /DEBUG /OPT:REF /OPT:ICF /OUT:..\..\livetest\plain-bin\winhttp.dll %O%\plain.obj %O%\hidden.obj %O%\common.obj %O%\bind.obj %O%\hook.obj %O%\platform.obj %O%\shot.obj %O%\probe.obj %O%\world.obj %O%\crash.obj %O%\buffer.obj %O%\trampoline.obj %O%\hde64.obj %O%\mh_hook.obj kernel32.lib user32.lib shell32.lib ole32.lib advapi32.lib bcrypt.lib dbghelp.lib windowscodecs.lib dxguid.lib uuid.lib || exit /b 1
echo TOOL BUILD OK
