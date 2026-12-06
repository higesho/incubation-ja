@echo off
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul
cd /d "%~dp0"
if not exist obj mkdir obj
if not exist out mkdir out
cl /nologo /utf-8 /D_CRT_SECURE_NO_WARNINGS /O2 /W3 /MT /LD /GS- /Foobj\ audio.c /Fe:out\audio.dll /link /DEF:audio.def kernel32.lib user32.lib winmm.lib || exit /b 1
copy /y out\audio.dll out\sound.dll >nul
