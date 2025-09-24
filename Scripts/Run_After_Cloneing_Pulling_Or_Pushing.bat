@echo off
setlocal

:: Set the path to the zip
set "ZIP_PATH=..\Content\__ExternalActors__\Levels\TestLevel\TestLevel\2\7S\T1JMUEEE59DUNYHJESX3FG.zip"
set "DEST_DIR=..\Content\__ExternalActors__\Levels\TestLevel\TestLevel\2\7S"

:: Use PowerShell to extract the zip
powershell -Command "Expand-Archive -Path '%ZIP_PATH%' -DestinationPath '%DEST_DIR%' -Force"

:: Check if unzip was successful, then delete the zip file
if exist "%DEST_DIR%\T1JMUEEE59DUNYHJESX3FG.uasset" (
    del "%ZIP_PATH%"
    echo Zip file deleted after successful unzip.
) else (
    echo Unzip failed or .uasset not found. Zip not deleted.
)

pause
