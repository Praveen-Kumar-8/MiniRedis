
@echo off
title MiniRedis Launcher

echo ================================
echo       Building MiniRedis
echo ================================

g++ -std=c++17 -pthread src/server.cpp src/MiniRedis.cpp -o server.exe -lws2_32

if errorlevel 1 (
    echo Server compilation failed!
    pause
    exit /b 1
)

g++ -std=c++17 src/client.cpp -o client.exe -lws2_32

if errorlevel 1 (
    echo Client compilation failed!
    pause
    exit /b 1
)

echo.
echo Build successful!
echo Starting server...

start "MiniRedis Server" cmd /k server.exe

timeout /t 1 /nobreak >nul

echo Starting client...
client.exe

pause
