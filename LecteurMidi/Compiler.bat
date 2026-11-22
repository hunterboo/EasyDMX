@echo off
chcp 65001 >nul
cd /d "%~dp0"
set "CSC=%WINDIR%\Microsoft.NET\Framework64\v4.0.30319\csc.exe"
if not exist "%CSC%" set "CSC=%WINDIR%\Microsoft.NET\Framework\v4.0.30319\csc.exe"
if not exist "%CSC%" (
  echo Compilateur C# introuvable : le .NET Framework 4 doit etre present.
  pause
  exit /b 1
)
echo Compilation de "Poune - Lecteur MIDI.exe"...
"%CSC%" /nologo /codepage:65001 /target:winexe /optimize+ /out:"Poune - Lecteur MIDI.exe" /r:System.dll /r:System.Drawing.dll /r:System.Windows.Forms.dll LecteurMidi.cs
if errorlevel 1 (
  echo.
  echo ECHEC de la compilation : copiez les messages ci-dessus a Claude.
  pause
  exit /b 1
)
echo.
echo OK : "Poune - Lecteur MIDI.exe" est pret.
pause
