# Relais_Controls

Small Arduino + Windows CLI setup to switch 2 relay outputs via USB serial.

## What this repo contains

- Arduino sketch for Arduino Uno: `2Relais_Controls_arduino_uno.ino`
  - Listens on the serial port for text commands: `<pin> <0|1>` followed by `\n`.
  - Only allows pins **7** and **8**.
  - Replies with `READY` on boot, and replies `OK <pin> <state>` on success.

- Windows CLI tool: `RelayControl_Uno.cpp`
  - Builds into `RelayControl_Uno.exe`.
 
- ESP8266 sketch: `2Relais_Controls_ESP.ino`
  - Expects **two bytes** on serial: `<pin>` then `<state>` as ASCII digits (example: `7` then `1`).
  - Maps incoming `7 -> GPIO13` and `8 -> GPIO15`.

- Windows CLI tool for ESP8266: `RelayControl_ESP.cpp`
  - Builds into `RelayControl_ESP.exe`.
  - Opens a Windows COM port and sends one command line to the Arduino.

- Convenience script: `Trigger_Power_Relay.bat`
  - Calls `RelayControl_Uno.exe` multiple times to switch pin 7 and pin 8.

## Quick examples

ESP8266 on COM7 (turn relay 7 ON):

```text
RelayControl_ESP.exe COM7 7 on
```

## Serial protocol (Arduino Uno sketch)

The Arduino expects exactly one command per line:

- Format: `<pin> <state>\n`
- `pin`: `7` or `8`
- `state`: `1` = ON, `0` = OFF

Examples that the Arduino accepts:

- `7 1\n`
- `7 0\n`
- `8 1\n`
- `8 0\n`

## Using RelayControl_Uno.exe

Command format:

```text
RelayControl_Uno.exe <COM port|port number> <pin> <on|off|1|0> [baud]
```

Examples (Arduino Uno on COM5):

```text
RelayControl_Uno.exe COM5 7 on
RelayControl_Uno.exe COM5 7 off
RelayControl_Uno.exe COM5 8 on
RelayControl_Uno.exe COM5 8 off
```

Port number shorthand (same as COM5):

```text
RelayControl_Uno.exe 5 7 on
```

### Multiple Arduino/ESP devices connected

`RelayControl_Uno.exe` does not auto-detect devices. You choose the device by selecting its COM port.

How to find COM ports on Windows:

- Device Manager → **Ports (COM & LPT)**
- Or PowerShell:

```powershell
Get-CimInstance Win32_SerialPort | Select-Object DeviceID,Name,PNPDeviceID
```

Important:

- Only one program can open a COM port at once. Close Arduino IDE Serial Monitor before using `RelayControl_Uno.exe`.
- Many Uno clones use the CH340 USB-serial chip and may require installing the CH340 driver.

## Using the batch script

The batch script supports two modes.

### Args mode (recommended)

```text
Trigger_Power_Relay.bat <COM port|port number> <pin> <on|off|1|0> [baud]
```

Examples:

```text
Trigger_Power_Relay.bat COM5 7 on
Trigger_Power_Relay.bat 5 8 off
```

### Demo mode (no args)

Edit `Trigger_Power_Relay.bat` and set the default port number:

```bat
set PORT=5
```

Then run it. It will switch:

- pin 7 off → on
- pin 8 off → on

## Build RelayControl_Uno.exe (Windows)

You need a C++ compiler.

### Quick build (recommended)

Run:

```bat
build_uno.bat
```

Notes:

- The script tries MSVC (`cl`) first (when run from a VS Developer Command Prompt), then falls back to `g++`.
- Clean outputs with:

```bat
build_uno.bat clean
```

### Option A: MSVC (Visual Studio / Build Tools)

From a **Developer Command Prompt for VS**:

```bat
cl /EHsc /std:c++17 RelayControl_Uno.cpp /Fe:RelayControl_Uno.exe
```

### Option B: MinGW-w64 g++

If `g++` is available:

```bat
g++ -std=c++17 -O2 -Wall -Wextra RelayControl_Uno.cpp -o RelayControl_Uno.exe
```

Notes:

- This tool is Windows-only because it uses `windows.h` and the Win32 serial API.
- Default baud rate is 115200 (matches the Arduino sketch). You can override it using the optional `[baud]` argument.

## Serial protocol (ESP8266 sketch)

`2Relais_Controls_ESP.ino` is different from the Uno sketch: it does **not** parse lines.

- It reads one byte for the pin (ASCII digit), then reads a second byte for the state (ASCII digit).
- Example payload to turn relay 7 on: bytes `{'7','1'}` (no spaces, no newline required).

Pins supported by the sketch:

- `7` maps to GPIO13
- `8` maps to GPIO15

## Using RelayControl_ESP.exe

Command format:

```text
RelayControl_ESP.exe <COM port|port number> <pin> <on|off|1|0> [baud]
```

Examples (ESP on COM7):

```text
RelayControl_ESP.exe COM7 7 on
RelayControl_ESP.exe COM7 7 off
RelayControl_ESP.exe COM7 8 on
RelayControl_ESP.exe COM7 8 off
```

## Build RelayControl_ESP.exe (Windows)

Quick build:

```bat
build_esp.bat
```

Clean outputs:

```bat
build_esp.bat clean
```
