@echo off
rem Copyright (C) 2026 TrollTaylor and contributors, GPL-3.0. Stranded Together 2.
rem Includes code from Stranded Together 2 by TrollTaylor, https://github.com/TrollTaylor/stranded-together-2 (changed for Death Stranding 2: Multiplayer).
setlocal
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
for /f "usebackq delims=" %%i in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSDIR=%%i"
call "%VSDIR%\VC\Auxiliary\Build\vcvars64.bat" >nul || exit /b 1
cd /d "%~dp0"
set "O=..\build\obj\hidden"
if not exist %O% mkdir %O%
if not exist ..\..\livetest\build mkdir ..\..\livetest\build
if exist %O%\hook.obj if not "%1"=="all" goto mod
cl /nologo /O2 /MT /W0 /c /Iminhook\include /Fo:%O%\ minhook\src\buffer.c minhook\src\trampoline.c minhook\src\hde\hde64.c || exit /b 1
cl /nologo /O2 /MT /W0 /c /Iminhook\include /Fo:%O%\mh_hook.obj minhook\src\hook.c || exit /b 1
set "FLAGS=/nologo /std:c++20 /O2 /MT /W3 /EHa /Zi /MP /utf-8 /permissive- /Zc:__cplusplus /DNOMINMAX /DWIN32_LEAN_AND_MEAN /D_CRT_SECURE_NO_WARNINGS /DUNICODE /D_UNICODE /I. /Iminhook\include"
cl %FLAGS% /c /Fd:%O%\hidden.pdb /Fo:%O%\ common.cpp bind.cpp hook.cpp platform.cpp shot.cpp probe.cpp world.cpp crash.cpp ear.cpp hidden.cpp || exit /b 1
cd ..\..\livetest\testenv\src
cl /nologo /std:c++20 /O2 /MT /W3 /EHsc /MP /utf-8 /permissive- /Zc:__cplusplus /DNOMINMAX /DWIN32_LEAN_AND_MEAN /D_CRT_SECURE_NO_WARNINGS /DUNICODE /D_UNICODE /Fo:..\..\..\mod\build\obj\hidden\ /Fe:..\..\build\st2-testenv.exe util.cpp scenario.cpp journal.cpp places.cpp game.cpp run.cpp main.cpp /link bcrypt.lib shell32.lib user32.lib advapi32.lib psapi.lib version.lib ole32.lib || exit /b 1
cd ..\..\..\mod\hidden
:mod
cl /nologo /std:c++17 /O2 /MT /W4 /WX /EHs-c- /GS /guard:cf /Zi /DUNICODE /D_UNICODE /DDS2COOP_ECHO_TEST /DDS2COOP_HIDDEN /MP /FS /Fo:%O%\ /Fd:%O%\mod.pdb /c ..\src\dllmain.cpp ..\src\seat2.cpp ..\src\seat3.cpp || exit /b 1
link /NOLOGO /DLL /IGNORE:4222 /DYNAMICBASE /NXCOMPAT /DEBUG /PDBALTPATH:winhttp.pdb /OPT:REF /OPT:ICF /OUT:..\..\livetest\build\winhttp.dll %O%\dllmain.obj %O%\seat2.obj %O%\seat3.obj %O%\hidden.obj %O%\common.obj %O%\bind.obj %O%\hook.obj %O%\platform.obj %O%\shot.obj %O%\probe.obj %O%\world.obj %O%\crash.obj %O%\ear.obj %O%\buffer.obj %O%\trampoline.obj %O%\hde64.obj %O%\mh_hook.obj ..\src\evenfall.res kernel32.lib user32.lib shell32.lib ole32.lib advapi32.lib bcrypt.lib dbghelp.lib windowscodecs.lib dxguid.lib uuid.lib || exit /b 1
echo HIDDEN BUILD OK
