@echo off
cd /d "%~dp0"
setlocal
set "headers=%USERPROFILE%\Boost\1.86.0"
if exist "include\boost\version.hpp" set "headers=include"
cl /nologo /EHsc /std:c++17 /utf-8 /O2 /MT /D_WIN32_WINNT=0x0A00 /DBOOST_ALL_NO_LIB /I"%headers%" *.cpp /Fe:delivery.exe /link ws2_32.lib mswsock.lib



