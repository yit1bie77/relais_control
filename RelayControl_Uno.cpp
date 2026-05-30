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

void printUsage() {
  std::cerr << "Usage: RelayControl_Uno.exe <COM port|port number> <pin> <on|off|1|0> [baud]\n";
  std::cerr << "Examples:\n";
  std::cerr << "  RelayControl_Uno.exe COM5 7 on\n";
  std::cerr << "  RelayControl_Uno.exe COM5 7 off\n";
  std::cerr << "  RelayControl_Uno.exe COM5 8 on\n";
  std::cerr << "  RelayControl_Uno.exe COM5 8 off\n";
  std::cerr << "  RelayControl_Uno.exe 5 7 on   (same as COM5)\n";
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
  dcb.fDtrControl = DTR_CONTROL_ENABLE;
  dcb.fRtsControl = RTS_CONTROL_ENABLE;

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
  Sleep(2000);

  const std::string command = std::to_string(pin) + " " + std::to_string(state) + "\n";
  DWORD bytesWritten = 0;
  if (!WriteFile(serialHandle, command.c_str(), static_cast<DWORD>(command.size()), &bytesWritten, nullptr) ||
      bytesWritten != command.size()) {
    std::cerr << "WriteFile failed. Error: " << GetLastError() << "\n";
    CloseHandle(serialHandle);
    return 6;
  }

  char responseBuffer[64] = {};
  DWORD bytesRead = 0;
  if (ReadFile(serialHandle, responseBuffer, sizeof(responseBuffer) - 1, &bytesRead, nullptr) && bytesRead > 0) {
    responseBuffer[bytesRead] = '\0';
    std::cout << responseBuffer;
  }

  CloseHandle(serialHandle);
  return 0;
}