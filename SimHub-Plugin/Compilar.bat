@echo off
cd /d "%~dp0"
title Compilador N-Labs Active Pedal Suite v1.0
color 0B

set SIMHUB_DIR=C:\Program Files (x86)\SimHub
set NET_DIR=C:\Windows\Microsoft.NET\Framework64\v4.0.30319
set WPF_DIR=%NET_DIR%\WPF

if not exist "%NET_DIR%\csc.exe" (
    set NET_DIR=C:\Windows\Microsoft.NET\Framework\v4.0.30319
    set WPF_DIR=%NET_DIR%\WPF
)

echo ========================================================
echo   COMPILANDO N-LABS ACTIVE PEDAL SUITE v1.0 (*.cs)...
echo ========================================================

"%NET_DIR%\csc.exe" /target:library /out:"%SIMHUB_DIR%\NLabs.ActivePedal.dll" /r:"%SIMHUB_DIR%\SimHub.Plugins.dll" /r:"%SIMHUB_DIR%\GameReaderCommon.dll" /r:"%SIMHUB_DIR%\MahApps.Metro.dll" /r:"System.dll" /r:"System.Core.dll" /r:"System.Xaml.dll" /r:"%WPF_DIR%\WindowsBase.dll" /r:"%WPF_DIR%\PresentationCore.dll" /r:"%WPF_DIR%\PresentationFramework.dll" /resource:"NLabsLogo.png",NLabs.Logo.png /resource:"NLabsIcon.png",NLabs.Icon.png *.cs

if errorlevel 1 (
    color 0C
    echo.
    echo [ERRO] Falha na compilacao. Verifique as mensagens acima.
) else (
    color 0A
    echo.
    echo [SUCESSO!] NLabs.ActivePedal.dll atualizada no SimHub!
    echo Reinicie o SimHub para carregar o monitor.
)
pause
