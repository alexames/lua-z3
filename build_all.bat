@echo off
setlocal enabledelayedexpansion

REM Build lua-z3 for all supported Lua versions (5.1 through 5.5) and LuaJIT.
REM Each version gets its own build directory and output DLL.
REM
REM Usage:
REM   build_all.bat                 - Build all versions
REM   build_all.bat 54 55 jit       - Build only specified versions
REM
REM Prerequisites:
REM   - CMake 3.21+
REM   - Visual Studio 2022
REM   - Python 3.8+
REM   - vcpkg (bootstrapped automatically by CMake)

set "SOURCE_DIR=%~dp0"
set "CMAKE=cmake"

REM If specific versions are given as arguments, use those. Otherwise build all.
set "VERSIONS="
if "%~1"=="" (
    set "VERSIONS=51 52 53 54 55 jit"
) else (
    :parse_args
    if "%~1"=="" goto :done_args
    set "VERSIONS=!VERSIONS! %~1"
    shift
    goto :parse_args
)
:done_args

for %%V in (%VERSIONS%) do (
    echo.
    echo ================================================================
    echo Building lua-z3 for Lua %%V
    echo ================================================================
    echo.

    set "BUILD_DIR=%SOURCE_DIR%build\lua%%V"

    REM CMake takes a dotted version (e.g. "54" -> "5.4")
    set "LV=%%V"
    set "LV=!LV:~0,1!.!LV:~1,1!"
    if "%%V"=="jit" set "LV=luajit"

    REM Configure. The dot keeps the final backslash from escaping the quote.
    "%CMAKE%" -S "%SOURCE_DIR%." -B "!BUILD_DIR!" ^
        -DLUA_VERSION=!LV! ^
        || (
            echo ERROR: CMake configure failed for Lua %%V
            exit /b 1
        )

    REM Build Release
    "%CMAKE%" --build "!BUILD_DIR!" --config Release || (
        echo ERROR: Build failed for Lua %%V
        exit /b 1
    )

    REM Copy the module, and the Lua library that it shares with the program that
    REM loads it, to a predictable location
    if not exist "%SOURCE_DIR%dist\lua%%V" mkdir "%SOURCE_DIR%dist\lua%%V"
    copy /Y "!BUILD_DIR!\Source\z3\Release\*.dll" "%SOURCE_DIR%dist\lua%%V\" >nul || (
        echo ERROR: No DLLs were built for Lua %%V
        exit /b 1
    )

    echo.
    echo Successfully built dist\lua%%V\z3_native.dll
)

echo.
echo ================================================================
echo All builds complete. DLLs are in the dist\ directory:
echo ================================================================
for %%V in (%VERSIONS%) do (
    if exist "%SOURCE_DIR%dist\lua%%V\z3_native.dll" (
        echo   dist\lua%%V\z3_native.dll
    )
)
echo.
