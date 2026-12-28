@echo off
chcp 65001 >nul
cd /d "D:\MyData\工作文件存档\研究\python学习\自编程序\FileMoverC"

call "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvarsall.bat" x64

if exist icon.ico (
    rc /n resource.rc
    cl /O2 /MT /W0 /Fe:FileMover.exe src\main.c resource.res /link user32.lib gdi32.lib comdlg32.lib shell32.lib ole32.lib shlwapi.lib
) else (
    cl /O2 /MT /W0 /Fe:FileMover.exe src\main.c /link user32.lib gdi32.lib comdlg32.lib shell32.lib ole32.lib shlwapi.lib
)

if %errorlevel% equ 0 (
    echo.
    echo ====================
    echo   SUCCESS!
    echo ====================
    dir FileMover.exe
) else (
    echo.
    echo ====================
    echo   FAILED!
    echo ====================
)

pause
