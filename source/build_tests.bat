@echo off
rem Builds the offline test bench (never starts the game).
setlocal
for %%Y in (2022 2019) do for %%E in (BuildTools Community Professional Enterprise) do if exist "%ProgramFiles(x86)%\Microsoft Visual Studio\%%Y\%%E\VC\Auxiliary\Build\vcvars32.bat" if not defined VCV set "VCV=%ProgramFiles(x86)%\Microsoft Visual Studio\%%Y\%%E\VC\Auxiliary\Build\vcvars32.bat"
call "%VCV%" >nul 2>nul
cd /d "%~dp0tests"
if not exist obj mkdir obj
cl /nologo /std:c++17 /Od /MT /EHsc /utf-8 /D_CRT_SECURE_NO_WARNINGS /Fo:obj\ test_words.cpp /Fe:obj\test_words.exe
cl /nologo /std:c++17 /O2 /MT /EHa /W2 /utf-8 /D_CRT_SECURE_NO_WARNINGS /DTC_TEST /DUNICODE /D_UNICODE /MP /Fo:obj\ sim.cpp ..\plugin\ai.cpp ..\plugin\engine.cpp ..\plugin\ui.cpp ..\plugin\llm.cpp ..\plugin\main.cpp /Fe:obj\sim.exe /link user32.lib gdi32.lib msimg32.lib shell32.lib winhttp.lib
