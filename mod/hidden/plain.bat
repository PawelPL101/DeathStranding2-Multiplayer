@echo off
setlocal
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
for /f "usebackq delims=" %%i in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSDIR=%%i"
call "%VSDIR%\VC\Auxiliary\Build\vcvars64.bat" >nul || exit /b 1
cd /d "%~dp0"
set "O=..\build\obj\hidden"
if not exist ..\..\livetest\plain-bin mkdir ..\..\livetest\plain-bin
cl /nologo /std:c++17 /O2 /MT /W4 /WX /Zi /DUNICODE /D_UNICODE /Fo:%O%\ /Fd:%O%\plain.pdb /c plain.cpp || exit /b 1
link /NOLOGO /DLL /IGNORE:4222 /DYNAMICBASE /NXCOMPAT /DEBUG /OPT:REF /OPT:ICF /OUT:..\..\livetest\plain-bin\winhttp.dll %O%\plain.obj %O%\hidden.obj %O%\common.obj %O%\bind.obj %O%\hook.obj %O%\platform.obj %O%\shot.obj %O%\probe.obj %O%\world.obj %O%\crash.obj %O%\ear.obj %O%\buffer.obj %O%\trampoline.obj %O%\hde64.obj %O%\mh_hook.obj kernel32.lib user32.lib shell32.lib ole32.lib advapi32.lib bcrypt.lib dbghelp.lib windowscodecs.lib dxguid.lib uuid.lib || exit /b 1
echo PLAIN BUILD OK
