@echo off
call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul
cl /nologo /W4 /O2 /MT /LD xinput_stick_tank.c /Fe:XINPUT9_1_0.dll /link /DEF:xinput_stick_tank.def
