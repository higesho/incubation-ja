@echo off
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul
cd /d "%~dp0"
set O=obj\release
set OUT=out\DPLAYX.dll
set DEF=
if "%1"=="test" (
  set O=obj\test
  set OUT=test\DPLAYX.dll
  set DEF=/DINCJP_TEST
)
if not exist %O% mkdir %O%
if not exist out mkdir out
if not exist test mkdir test
rc /nologo /fo %O%\incjp.res incjp.rc || exit /b 1
cl /nologo /utf-8 /D_CRT_SECURE_NO_WARNINGS /O2 /W3 /MT /LD /GS- %DEF% /Fo%O%\ incjp.c %O%\incjp.res /Fe:%OUT% /link /DEF:dplayx.def kernel32.lib user32.lib || exit /b 1
