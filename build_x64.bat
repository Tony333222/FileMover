@echo off
chcp 65001 >nul
cd /d "d:\MyData\Desktop\pyprogram\文件批量复制"

call "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvarsall.bat" x64

if exist FileMoverC\icon.ico (
    rc /n FileMoverC\resource.rc
    cl /O2 /MT /W0 /Fe:FileMoverC\FileMover.exe FileMoverC\src\main.c FileMoverC\resource.res /link user32.lib gdi32.lib comdlg32.lib shell32.lib ole32.lib shlwapi.lib
) else (
    cl /O2 /MT /W0 /Fe:FileMoverC\FileMover.exe FileMoverC\src\main.c /link user32.lib gdi32.lib comdlg32.lib shell32.lib ole32.lib shlwapi.lib
)

if %errorlevel% equ 0 (
    echo.
    echo ====================
    echo   SUCCESS!
    echo ====================
    dir FileMoverC\FileMover.exe
) else (
    echo.
    echo ====================
    echo   FAILED!
    echo ====================
)

pause