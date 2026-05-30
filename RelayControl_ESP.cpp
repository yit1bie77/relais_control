#include <windows.h>

#include <algorithm>
#include <cctype>
#include <iostream>
#include <string>

namespace {

constexpr DWORD kBaudRate = CBR_115200;

std::string normalizePortName(const std::string& rawPort) {
  if (rawPort.empty()) {
    return "";
  }

  if (rawPort.rfind("\\\\.\\", 0) == 0) {
    return rawPort;
  }

  if (rawPort.rfind("COM", 0) == 0 || rawPort.rfind("com", 0) == 0) {
    return "\\\\.\\" + rawPort;
  }

  return "\\\\.\\COM" + rawPort;
}

bool parseState(const std::string& rawState, int& state) {
  std::string normalized = rawState;
  std::transform(normalized.begin(), normalized.end(), normalized.begin(), [](unsigned char character) {
    return static_cast<char>(std::tolower(character));
  });

  if (normalized == "1" || normalized == "on" || normalized == "high") {
    state = 1;
    return true;
  }

  if (normalized == "0" || normalized == "off" || normalized == "low") {
    state = 0;
    return true;
  }

  return false;
}

bool isSupportedRelayPin(int pin) {
  // The ESP sketch maps incoming 7 -> GPIO13 and 8 -> GPIO15.
  return pin == 7 || pin == 8;
}

void printUsage() {
  std::cerr << "Usage: RelayControl_ESP.exe <COM port|port number> <pin> <on|off|1|0> [baud]\n";
  std::cerr << "Notes: This matches 2Relais_Controls_ESP.ino, which expects two bytes: '<pin>' then '<state>' (ASCII digits).\n";
  std::cerr << "Examples:\n";
  std::cerr << "  RelayControl_ESP.exe COM7 7 on\n";
  std::cerr << "  RelayControl_ESP.exe COM7 7 off\n";
  std::cerr << "  RelayControl_ESP.exe COM7 8 on\n";
  std::cerr << "  RelayControl_ESP.exe COM7 8 off\n";
  std::cerr << "  RelayControl_ESP.exe 7 7 on   (same as COM7)\n";
}

}  // namespace

int main(int argc, char* argv[]) {
  if (argc < 4 || argc > 5) {
    printUsage();
    return 1;
  }

  const std::string portName = normalizePortName(argv[1]);

  int pin = 0;
  try {
    pin = std::stoi(argv[2]);
  } catch (...) {
    std::cerr << "Invalid pin number.\n";
    return 1;
  }

  if (!isSupportedRelayPin(pin)) {
    std::cerr << "Unsupported pin. Use 7 or 8 (mapped to GPIO13/GPIO15 in the ESP sketch).\n";
    return 1;
  }

  int state = 0;
  if (!parseState(argv[3], state)) {
    std::cerr << "Invalid state. Use on/off or 1/0.\n";
    return 1;
  }

  DWORD baudRate = kBaudRate;
  if (argc == 5) {
    try {
      baudRate = static_cast<DWORD>(std::stoul(argv[4]));
    } catch (...) {
      std::cerr << "Invalid baud rate.\n";
      return 1;
    }
  }

  HANDLE serialHandle = CreateFileA(
      portName.c_str(),
      GENERIC_READ | GENERIC_WRITE,
      0,
      nullptr,
      OPEN_EXISTING,
      0,
      nullptr);

  if (serialHandle == INVALID_HANDLE_VALUE) {
    std::cerr << "Failed to open " << portName << ". Error: " << GetLastError() << "\n";
    return 2;
  }

  DCB dcb = {};
  dcb.DCBlength = sizeof(dcb);
  if (!GetCommState(serialHandle, &dcb)) {
    std::cerr << "GetCommState failed. Error: " << GetLastError() << "\n";
    CloseHandle(serialHandle);
    return 3;
  }

  dcb.BaudRate = baudRate;
  dcb.ByteSize = 8;
  dcb.Parity = NOPARITY;
  dcb.StopBits = ONESTOPBIT;
  dcb.fBinary = TRUE;

  // Avoid toggling ESP auto-reset/boot wiring unless needed.
  dcb.fDtrControl = DTR_CONTROL_DISABLE;
  dcb.fRtsControl = RTS_CONTROL_DISABLE;

  if (!SetCommState(serialHandle, &dcb)) {
    std::cerr << "SetCommState failed. Error: " << GetLastError() << "\n";
    CloseHandle(serialHandle);
    return 4;
  }

  COMMTIMEOUTS timeouts = {};
  timeouts.ReadIntervalTimeout = 50;
  timeouts.ReadTotalTimeoutConstant = 1000;
  timeouts.ReadTotalTimeoutMultiplier = 0;
  timeouts.WriteTotalTimeoutConstant = 1000;
  timeouts.WriteTotalTimeoutMultiplier = 0;

  if (!SetCommTimeouts(serialHandle, &timeouts)) {
    std::cerr << "SetCommTimeouts failed. Error: " << GetLastError() << "\n";
    CloseHandle(serialHandle);
    return 5;
  }

  PurgeComm(serialHandle, PURGE_RXCLEAR | PURGE_TXCLEAR);
  Sleep(500);

  const char payload[2] = {static_cast<char>('0' + pin), static_cast<char>('0' + state)};
  DWORD bytesWritten = 0;
  if (!WriteFile(serialHandle, payload, static_cast<DWORD>(sizeof(payload)), &bytesWritten, nullptr) ||
      bytesWritten != sizeof(payload)) {
    std::cerr << "WriteFile failed. Error: " << GetLastError() << "\n";
    CloseHandle(serialHandle);
    return 6;
  }

  // Read any response the sketch prints (best-effort).
  char responseBuffer[256] = {};
  DWORD bytesRead = 0;
  if (ReadFile(serialHandle, responseBuffer, sizeof(responseBuffer) - 1, &bytesRead, nullptr) && bytesRead > 0) {
    responseBuffer[bytesRead] = '\0';
    std::cout << responseBuffer;
  }

  CloseHandle(serialHandle);
  return 0;
}
