@echo off
rem Builds IkemenGv.exe, the Xbox host app (a desktop exe run as an Xbox app: /APPCONTAINER)
call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /std:c++20 /EHsc /O2 /Zi /MD /DUNICODE /D_UNICODE /Fo:out\ /Fd:out\ host.cpp /link /APPCONTAINER /SUBSYSTEM:WINDOWS /DEBUG /OUT:out\IkemenGv.exe /PDB:out\IkemenGv.pdb || exit /b 1
echo built out\IkemenGv.exe
