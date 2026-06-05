#include <windows.h>

#include <algorithm>
#include <cctype>
#include <iostream>
#include <string>
#include <vector>

namespace {

constexpr DWORD kBaudRate = CBR_115200;
constexpr DWORD kReadAfterWriteMs = 1200;
constexpr DWORD kWaitForReadyMs = 1500;

bool readSerialChunk(HANDLE serialHandle, std::string& out) {
  char buffer[256] = {};
  DWORD bytesRead = 0;
  if (!ReadFile(serialHandle, buffer, sizeof(buffer) - 1, &bytesRead, nullptr)) {
    return false;
  }
  if (bytesRead == 0) {
    return true;
  }
  out.append(buffer, buffer + bytesRead);
  return true;
}

bool waitForArduinoReady(HANDLE serialHandle) {
  std::string startup;
  const DWORD startTick = GetTickCount();
  while (GetTickCount() - startTick < kWaitForReadyMs) {
    if (!readSerialChunk(serialHandle, startup)) {
      return false;
    }
    if (startup.find("Ready.") != std::string::npos || startup.find("Ready") != std::string::npos) {
      return true;
    }
  }
  return true;  // Not fatal: some sketches won't print "Ready".
}

std::string formatWindowsError(DWORD errorCode) {
  if (errorCode == 0) {
    return "No error information available.";
  }

  LPSTR messageBuffer = nullptr;
  const DWORD flags = FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS;
  const DWORD length = FormatMessageA(
      flags,
      nullptr,
      errorCode,
      MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT),
      reinterpret_cast<LPSTR>(&messageBuffer),
      0,
      nullptr);

  std::string message;
  if (length != 0 && messageBuffer != nullptr) {
    message.assign(messageBuffer, length);
    LocalFree(messageBuffer);
  } else {
    message = "Unknown error.";
  }

  while (!message.empty() && (message.back() == '\r' || message.back() == '\n' || message.back() == ' ')) {
    message.pop_back();
  }

  return message;
}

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
  std::cerr << "Usage: RelayControl_Uno.exe --list-ports\n";
  std::cerr << "Usage: RelayControl_Uno.exe <COM port|port number> <pin> <on|off|1|0> [pin2 state2] [--active-high] [baud]\n";
  std::cerr << "       RelayControl_Uno.exe <COM port|port number> <pin> <on|off|1|0> [pin2 state2] [--active-high] --baud <baud>\n";
  std::cerr << "       RelayControl_Uno.exe <COM port|port number> --status [baud]\n";
  std::cerr << "Examples:\n";
  std::cerr << "  RelayControl_Uno.exe COM<port> 7 on\n";
  std::cerr << "  RelayControl_Uno.exe COM<port> 7 off\n";
  std::cerr << "  RelayControl_Uno.exe COM<port> 8 on\n";
  std::cerr << "  RelayControl_Uno.exe COM<port> 8 off\n";
  std::cerr << "  RelayControl_Uno.exe 4 7 on   (same as COM4)\n";
  std::cerr << "  RelayControl_Uno.exe COM<port> 7 on 8 off\n";
  std::cerr << "  RelayControl_Uno.exe COM<port> 7 on 8 off --baud 115200\n";
  std::cerr << "  RelayControl_Uno.exe COM<port> 8 on --active-high  (use if your relay is HIGH=ON)\n";
  std::cerr << "  RelayControl_Uno.exe COM<port> --status\n";
  std::cerr << "  RelayControl_Uno.exe --list-ports\n";
}

std::vector<std::string> listComPorts() {
  std::vector<std::string> ports;
  char target[512] = {};

  for (int i = 1; i <= 256; ++i) {
    const std::string port = "COM" + std::to_string(i);
    const DWORD len = QueryDosDeviceA(port.c_str(), target, static_cast<DWORD>(sizeof(target)));
    if (len != 0) {
      ports.push_back(port);
    }
  }

  return ports;
}

}  // namespace

int main(int argc, char* argv[]) {
  if (argc < 2) {
    printUsage();
    return 1;
  }

  if (argc == 2 && (std::string(argv[1]) == "--list-ports" || std::string(argv[1]) == "--list")) {
    const auto ports = listComPorts();
    if (ports.empty()) {
      std::cout << "No COM ports found.\n";
      return 0;
    }

    std::cout << "Available COM ports:\n";
    for (const auto& p : ports) {
      std::cout << "  " << p << "\n";
    }
    return 0;
  }

  const std::string portName = normalizePortName(argv[1]);

  // Status mode: query Arduino for its current pin states.
  if (argc >= 3 && std::string(argv[2]) == "--status") {
    DWORD baudRate = kBaudRate;
    if (argc == 4) {
      try {
        baudRate = static_cast<DWORD>(std::stoul(argv[3]));
      } catch (...) {
        std::cerr << "Invalid baud rate.\n";
        return 1;
      }
    } else if (argc != 3) {
      printUsage();
      return 1;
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
      const DWORD error = GetLastError();
      std::cerr << "Failed to open " << portName << ". Error: " << error << " (" << formatWindowsError(error) << ")\n";
      std::cerr << "Tip: verify the COM port in Arduino IDE (Tools -> Port) and close any Serial Monitor/Plotter or other apps using the port.\n";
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
    timeouts.ReadTotalTimeoutConstant = 100;
    timeouts.ReadTotalTimeoutMultiplier = 0;
    timeouts.WriteTotalTimeoutConstant = 1000;
    timeouts.WriteTotalTimeoutMultiplier = 0;

    if (!SetCommTimeouts(serialHandle, &timeouts)) {
      std::cerr << "SetCommTimeouts failed. Error: " << GetLastError() << "\n";
      CloseHandle(serialHandle);
      return 5;
    }

    PurgeComm(serialHandle, PURGE_RXCLEAR | PURGE_TXCLEAR);
    (void)waitForArduinoReady(serialHandle);

    const std::string command = "?\n";
    DWORD bytesWritten = 0;
    if (!WriteFile(serialHandle, command.c_str(), static_cast<DWORD>(command.size()), &bytesWritten, nullptr) ||
        bytesWritten != command.size()) {
      const DWORD error = GetLastError();
      std::cerr << "WriteFile failed. Error: " << error << " (" << formatWindowsError(error) << ")\n";
      CloseHandle(serialHandle);
      return 6;
    }

    FlushFileBuffers(serialHandle);

    const DWORD startTick = GetTickCount();
    while (GetTickCount() - startTick < kReadAfterWriteMs) {
      std::string chunk;
      if (!readSerialChunk(serialHandle, chunk)) {
        const DWORD error = GetLastError();
        std::cerr << "ReadFile failed. Error: " << error << " (" << formatWindowsError(error) << ")\n";
        break;
      }

      if (chunk.empty()) {
        continue;
      }
      std::cout << chunk;
    }

    CloseHandle(serialHandle);
    return 0;
  }

  if (argc < 4) {
    printUsage();
    return 1;
  }

  int pin1 = 0;
  try {
    pin1 = std::stoi(argv[2]);
  } catch (...) {
    std::cerr << "Invalid pin number.\n";
    return 1;
  }

  int state1 = 0;
  if (!parseState(argv[3], state1)) {
    std::cerr << "Invalid state. Use on/off or 1/0.\n";
    return 1;
  }

  // Most relay modules are active-low (LOW=connected/energized). Default to that.
  bool activeLow = true;

  bool hasSecondPair = false;
  int pin2 = 0;
  int state2 = 0;

  DWORD baudRate = kBaudRate;

  int argIndex = 4;

  auto parseBaud = [&](const char* rawBaud) -> bool {
    try {
      baudRate = static_cast<DWORD>(std::stoul(rawBaud));
      return true;
    } catch (...) {
      return false;
    }
  };

  auto parseOptionalBaudFlag = [&]() -> bool {
    if (argIndex < argc && (std::string(argv[argIndex]) == "--baud" || std::string(argv[argIndex]) == "-b")) {
      ++argIndex;
      if (argIndex >= argc || !parseBaud(argv[argIndex])) {
        std::cerr << "Invalid baud rate.\n";
        return false;
      }
      ++argIndex;
    }
    return true;
  };

  auto parseOptionalActiveLevelFlag = [&]() {
    if (argIndex >= argc) {
      return;
    }

    const std::string flag = argv[argIndex];
    if (flag == "--active-low" || flag == "--invert") {
      activeLow = true;
      ++argIndex;
      return;
    }

    if (flag == "--active-high" || flag == "--no-active-low") {
      activeLow = false;
      ++argIndex;
      return;
    }
  };

  if (argIndex < argc) {
    parseOptionalActiveLevelFlag();
    if (!parseOptionalBaudFlag()) {
      return 1;
    }
  }

  if (argIndex < argc) {
    const int remaining = argc - argIndex;

    if (remaining == 1) {
      if (!parseBaud(argv[argIndex])) {
        std::cerr << "Invalid baud rate.\n";
        return 1;
      }
      ++argIndex;
    } else {
      try {
        pin2 = std::stoi(argv[argIndex]);
      } catch (...) {
        std::cerr << "Invalid second pin number.\n";
        return 1;
      }
      ++argIndex;

      if (argIndex >= argc || !parseState(argv[argIndex], state2)) {
        std::cerr << "Invalid second state. Use on/off or 1/0.\n";
        return 1;
      }
      ++argIndex;
      hasSecondPair = true;

      if (argIndex < argc) {
        parseOptionalActiveLevelFlag();
        if (!parseOptionalBaudFlag()) {
          return 1;
        }
      }

      if (argIndex < argc) {
        parseOptionalActiveLevelFlag();

        if (argIndex < argc) {
          if (argc - argIndex != 1 || !parseBaud(argv[argIndex])) {
            std::cerr << "Invalid baud rate.\n";
            return 1;
          }
          ++argIndex;
        }
      }
    }
  }

  if (argIndex != argc) {
    printUsage();
    return 1;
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
    const DWORD error = GetLastError();
    std::cerr << "Failed to open " << portName << ". Error: " << error << " (" << formatWindowsError(error) << ")\n";
    std::cerr << "Tip: verify the COM port in Arduino IDE (Tools -> Port) and close any Serial Monitor/Plotter or other apps using the port.\n";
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
  timeouts.ReadTotalTimeoutConstant = 100;
  timeouts.ReadTotalTimeoutMultiplier = 0;
  timeouts.WriteTotalTimeoutConstant = 1000;
  timeouts.WriteTotalTimeoutMultiplier = 0;

  if (!SetCommTimeouts(serialHandle, &timeouts)) {
    std::cerr << "SetCommTimeouts failed. Error: " << GetLastError() << "\n";
    CloseHandle(serialHandle);
    return 5;
  }

  PurgeComm(serialHandle, PURGE_RXCLEAR | PURGE_TXCLEAR);
  (void)waitForArduinoReady(serialHandle);

  const int arduinoState1 = activeLow ? (state1 ? 0 : 1) : state1;
  const int arduinoState2 = activeLow ? (state2 ? 0 : 1) : state2;

  std::string command = std::to_string(pin1) + "," + std::to_string(arduinoState1);
  if (hasSecondPair) {
    command += "," + std::to_string(pin2) + "," + std::to_string(arduinoState2);
  }
  command += "\n";

  DWORD bytesWritten = 0;
  if (!WriteFile(serialHandle, command.c_str(), static_cast<DWORD>(command.size()), &bytesWritten, nullptr) ||
      bytesWritten != command.size()) {
    const DWORD error = GetLastError();
    std::cerr << "WriteFile failed. Error: " << error << " (" << formatWindowsError(error) << ")\n";
    CloseHandle(serialHandle);
    return 6;
  }

  FlushFileBuffers(serialHandle);

  // Read and print any Arduino output (ACK/status) for a short window.
  const DWORD startTick = GetTickCount();
  while (GetTickCount() - startTick < kReadAfterWriteMs) {
    std::string chunk;
    if (!readSerialChunk(serialHandle, chunk)) {
      const DWORD error = GetLastError();
      std::cerr << "ReadFile failed. Error: " << error << " (" << formatWindowsError(error) << ")\n";
      break;
    }

    if (chunk.empty()) {
      continue;
    }
    std::cout << chunk;
  }

  CloseHandle(serialHandle);
  return 0;
}