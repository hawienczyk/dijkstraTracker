@echo off
rem 
cd /d "%~dp0"
set PATH=C:\msys64\ucrt64\bin;%PATH%
g++ -std=c++11 -Wall -Wextra -isystem third_party main.cpp -static -o nav.exe
if errorlevel 1 pause
