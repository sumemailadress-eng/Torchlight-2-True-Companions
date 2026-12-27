@echo off
rem Builds Plugin_Companions.dll (32-bit). Needs Visual Studio 2019 or 2022 Build Tools with the C++ workload.
setlocal
for %%Y in (2022 2019) do for %%E in (BuildTools Community Professional Enterprise) do if exist "%ProgramFiles(x86)%\Microsoft Visual Studio\%%Y\%%E\VC\Auxiliary\Build\vcvars32.bat" if not defined VCV set "VCV=%ProgramFiles(x86)%\Microsoft Visual Studio\%%Y\%%E\VC\Auxiliary\Build\vcvars32.bat"
if not defined VCV echo Visual Studio Build Tools not found & exit /b 1
call "%VCV%" >nul
cd /d "%~dp0plugin"
if not exist obj mkdir obj
cl /nologo /std:c++17 /O2 /MT /EHa /W3 /utf-8 /DUNICODE /D_UNICODE /MP /Fo:obj\ ai.cpp engine.cpp ui.cpp llm.cpp main.cpp /LD /link /OUT:..\Plugin_Companions.dll /IMPLIB:obj\p.lib user32.lib shell32.lib winhttp.lib
