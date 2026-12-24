@echo off
REM Edit these two paths, then double-click this file.
set ROMS=D:\roms
set SD=E:\
python "%~dp0boxart_scraper.py" --roms "%ROMS%" --sd "%SD%" --dry-run
echo.
echo If the list looks right, run the same command without --dry-run.
pause
