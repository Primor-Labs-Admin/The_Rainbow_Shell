@echo off
cd /d "%~dp0"
python -c "import PySide6, PIL" 2>nul || python -m pip install -r requirements.txt || (pause & exit /b 1)
python -m rainbow_assets gui "%USERPROFILE%\Rainbow_Shell_Asset_Archive" || pause
