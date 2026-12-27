@echo off
setlocal
call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul
cl /nologo /W4 /O2 /MT /LD warlords\xinput_stick_tank.c /Fo:warlords\ /Fe:warlords\XINPUT9_1_0.dll /link /DEF:warlords\xinput_stick_tank.def
rem REFRAMEWORK is the folder of a REFramework checkout
cl /nologo /W4 /O2 /MT /EHsc /std:c++20 /LD /I %REFRAMEWORK%\include onimusha2\stick_tank_controls.cpp /Fo:onimusha2\ /Fe:onimusha2\stick_tank_controls.dll
endlocal
call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars32.bat" >nul
cl /nologo /W4 /O2 /MT /LD onimusha3\xinput13_stick_tank.c /Fo:onimusha3\ /Fe:onimusha3\xinput1_3.dll /link /DEF:onimusha3\xinput13_stick_tank.def
