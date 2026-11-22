@echo off
call "C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
if errorlevel 1 exit /b %errorlevel%
cl /nologo /EHsc /std:c++17 /Zi /Od "%~1" /Fe:zed-cpp-debug.exe /link /DEBUG
exit /b %errorlevel%
