# Arduino Nano Bidirectional Classroom Attendance TFT Monitor

[![Platform: Arduino Nano](https://img.shields.io/badge/Platform-Arduino_Nano-00979D?style=flat-square&logo=arduino&logoColor=white)](https://github.com/ALWINTR/Nano-Classroom-Attendance-TFT)
[![License: MIT](https://img.shields.io/badge/License-MIT-blue?style=flat-square)](LICENSE)

Bidirectional doorway people counter built on **Arduino Nano** using sequential **dual LM393 IR beam sensors** (`D2` Entrance / `D3` Interior) with a **2-second state timeout**, underflow protection, and a **1.8" ST7735 SPI TFT** live dashboard displaying virtual LEDs, directional entry/exit arrows, and capacity bar (`MAX_CAPACITY = 30`).

## Pinout

| Module | Arduino Nano Pins |
| :--- | :--- |
| ST7735 1.8" SPI TFT | `CS=D10`, `DC=D9`, `RST=D8`, `SCK=D13`, `MOSI=D11` |
| Entry / Exit IR Sensors | `IR1=D2` (Entrance), `IR2=D3` (Interior) |
