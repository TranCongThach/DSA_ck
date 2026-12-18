@echo off
rem Cach dung: build.bat [test^|app^|bench^|demo]
setlocal
cd /d "%~dp0"
if not exist build mkdir build
set CXX=g++ -std=c++14 -O2 -Wall -Wextra
set CORE=src\core\engine.cpp
set STORE=src\storage\csv_storage.cpp
if "%~1"=="test" goto test
if "%~1"=="app" goto app
if "%~1"=="bench" goto bench
if "%~1"=="demo" goto demo
echo Cach dung: build.bat [test^|app^|bench^|demo]
exit /b 2

:test
set FAILED=0
call :one hash_table
call :one indexed_heap
call :one recent_list
call :one engine %CORE%
call :one random %CORE%
call :one storage %STORE%
call :one data_gen bench\data_gen.cpp %CORE%
call :one menu src\ui\menu.cpp %CORE% %STORE%
if "%FAILED%"=="0" (echo TAT CA TEST QUA) else (echo CO %FAILED% BO TEST LOI)
if not "%FAILED%"=="0" exit /b 1
exit /b 0

:one
set NAME=%~1
if exist build\tmp_%NAME% rmdir /s /q build\tmp_%NAME%
mkdir build\tmp_%NAME%
%CXX% tests\test_%NAME%.cpp %2 %3 %4 -o build\test_%NAME%.exe
if errorlevel 1 goto onefail
build\test_%NAME%.exe build/tmp_%NAME%
rem Crash tra ve ma am, "if errorlevel 1" khong bat duoc.
if not "%errorlevel%"=="0" goto onefail
exit /b 0
:onefail
set /a FAILED+=1
exit /b 0

:app
%CXX% src\main.cpp src\ui\menu.cpp %CORE% %STORE% -o build\kho_hang.exe || exit /b 1
echo Da tao build\kho_hang.exe
exit /b 0

:bench
%CXX% -DBENCH_COMMAND="\"%CXX%\"" bench\bench.cpp bench\data_gen.cpp %CORE% -o build\bench.exe || exit /b 1
build\bench.exe bench/results
exit /b %errorlevel%

:demo
call "%~f0" app || exit /b 1
if not exist data\demo mkdir data\demo
copy /y data\mau\*.csv data\demo >nul
build\kho_hang.exe data/demo
exit /b %errorlevel%
