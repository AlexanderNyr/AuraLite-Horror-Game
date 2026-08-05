@echo off
setlocal
set "ROOT=%~dp0"
title Building AnxietyHorror
echo =========================================================
echo    AnxietyHorror - Windows Release Build
 echo =========================================================

where cmake >nul 2>nul
if errorlevel 1 (
    echo [ERROR] CMake was not found in PATH.
    echo Install CMake and a supported C++ compiler, then try again.
    goto :failure
)

if not exist "%ROOT%build" mkdir "%ROOT%build"
if errorlevel 1 (
    echo [ERROR] Could not create "%ROOT%build".
    goto :failure
)

echo [INFO] Configuring Release build...
cmake -S "%ROOT%" -B "%ROOT%build" -DCMAKE_BUILD_TYPE=Release
if errorlevel 1 (
    echo [ERROR] CMake configuration failed.
    goto :failure
)

echo [INFO] Building...
cmake --build "%ROOT%build" --config Release
if errorlevel 1 (
    echo [ERROR] Compilation failed.
    goto :failure
)

set "SOURCE_EXE="
if exist "%ROOT%build\Release\AnxietyHorror.exe" set "SOURCE_EXE=%ROOT%build\Release\AnxietyHorror.exe"
if exist "%ROOT%build\AnxietyHorror.exe" set "SOURCE_EXE=%ROOT%build\AnxietyHorror.exe"
if "%SOURCE_EXE%"=="" (
    echo [ERROR] Build completed but AnxietyHorror.exe was not found.
    goto :failure
)

copy /y "%SOURCE_EXE%" "%ROOT%AnxietyHorror.exe" >nul
if errorlevel 1 (
    echo [ERROR] Could not copy the executable to the repository root.
    goto :failure
)

if not exist "%ROOT%AnxietyHorror.exe" (
    echo [ERROR] Copy command returned success but the executable is missing.
    goto :failure
)

echo [SUCCESS] Build completed successfully.
echo [INFO] Executable: "%ROOT%AnxietyHorror.exe"
endlocal
exit /b 0

:failure
echo [FAIL] Build did not complete. See messages above.
endlocal
exit /b 1
