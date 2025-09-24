@echo off
setlocal

REM Set project directory and paths
set PROJECT_DIR=C:\Users\antho\Desktop\AnthonysFolder\Games\pvh_landing\div\03\PVH
set UBT_PATH=C:\Program Files\Epic Games\UE_5.5\Engine\Binaries\DotNET\UnrealBuildTool\UnrealBuildTool.dll
set UPROJECT_PATH="%PROJECT_DIR%\PrimevalHorizon.uproject"
set LOG_FILE=%PROJECT_DIR%\BuildLog.txt

REM Change to the project directory
cd /d "%PROJECT_DIR%"

REM Check if dotnet is installed
where dotnet >nul 2>&1
if %ERRORLEVEL% neq 0 (
    echo ❌ 'dotnet' is not in your PATH. Install the .NET SDK or add it to your PATH.
    pause
    exit /b 1
)

echo 🔧 Starting build... (output will be logged to BuildLog.txt)
echo. > "%LOG_FILE%"

REM Run UnrealBuildTool via dotnet and log output
powershell -NoLogo -NoProfile -Command ^
    "& { dotnet \"\"\"%UBT_PATH%\"\"\" PrimevalHorizonEditor Win64 Development -Project=%UPROJECT_PATH% -WaitMutex -FromMsBuild -architecture=x64 2>&1 | Tee-Object -FilePath '%LOG_FILE%' }"

REM Check for build result
if %ERRORLEVEL% neq 0 (
    echo.
    echo ❌ Build FAILED with error code %ERRORLEVEL%
    echo See full log at: %LOG_FILE%
    pause
    exit /b %ERRORLEVEL%
) else (
    echo.
    echo ✅ Build SUCCEEDED!
    echo Output DLL should be in: %PROJECT_DIR%\Binaries\Win64
    pause
)

endlocal
