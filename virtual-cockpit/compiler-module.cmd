@echo off
cd /d "%~dp0"
set "PATH=%PATH%;C:\Program Files (x86)\Microsoft Visual Studio\Installer"
call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul
cl /nologo /utf-8 /std:c++17 /EHsc /O2 /MT /W3 /DNOMINMAX /D_CRT_SECURE_NO_WARNINGS /LD module.cpp gdiplus.lib user32.lib /link /OUT:"Virtualcockpit++.asi" || exit /b 1
