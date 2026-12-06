@echo off
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul
cd /d "%~dp0"
if not exist obj mkdir obj
if not exist out mkdir out
rc /nologo /fo obj\launcher.res launcher.rc || exit /b 1
cl /nologo /utf-8 /D_CRT_SECURE_NO_WARNINGS /O2 /W3 /MT /GS- /Foobj\ launcher.c obj\launcher.res /Fe:out\Launcher.exe /link /SUBSYSTEM:WINDOWS kernel32.lib user32.lib advapi32.lib || exit /b 1
