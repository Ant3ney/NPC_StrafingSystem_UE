@echo off
setlocal

:: Set full path to the asset
set "ASSET_PATH=..\Content\__ExternalActors__\Levels\TestLevel\TestLevel\2\7S\T1JMUEEE59DUNYHJESX3FG.uasset"

:: Set zip path WITHOUT .uasset in the name
set "ZIP_PATH=..\Content\__ExternalActors__\Levels\TestLevel\TestLevel\2\7S\T1JMUEEE59DUNYHJESX3FG.zip"

:: Delete existing zip if it exists
if exist "%ZIP_PATH%" del "%ZIP_PATH%"

:: Use PowerShell to create the zip
powershell -Command "Compress-Archive -Path '%ASSET_PATH%' -DestinationPath '%ZIP_PATH%'"

:: Check if zip was created successfully, then delete original
if exist "%ZIP_PATH%" (
    del "%ASSET_PATH%"
    echo Original .uasset deleted after zipping.
) else (
    echo Failed to create zip. Original .uasset not deleted.
)

echo Asset zipped to: %ZIP_PATH%
pause
