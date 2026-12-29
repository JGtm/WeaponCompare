@echo off
rem Builds the plugin and checks it outside the game.
cd /d "%~dp0"
call ..\src\build.bat || exit /b 1
cd /d "%~dp0"
cl /nologo /W3 /D_CRT_SECURE_NO_WARNINGS /O2 /EHa /MT /std:c++17 essai_armes.cpp /Fe:essai_armes.exe || exit /b 1
cl /nologo /W3 /O2 /LD /MT faux_xinput.cpp /Fe:xinput1_4.dll || exit /b 1
if "%1"=="construire" exit /b 0
copy /y ..\src\weapon_compare.asi . >nul
.\essai_armes.exe "%CD%\weapon_compare.asi" "%CD%\xinput1_4.dll" || exit /b 1
.\essai_armes.exe "%CD%\weapon_compare.asi" "%CD%\xinput1_4.dll" fiche
