#include <cstring>
#include <iostream>
#include <stdexcept>

#include <ws2tcpip.h>

#include "socket_utils.hpp"

int main(const int argc, const char* const* const argv)
{
  const int expectedArgCount = 1;
  if (argc != expectedArgCount) {
    std::cerr << "Usage: " << argv[0] << '\n';
    return EXIT_INVALID_ARGS_CODE;
  }

  try {
    const WsaSession wsaSession;
    const UniqueSocket serverSocket(socket(AF_INET, SOCK_STREAM, IPPROTO_TCP));
    if (!serverSocket.isValid()) {
      std::cerr << "Failed to create server socket: " << WSAGetLastError() << '\n';
      return EXIT_RUNTIME_ERROR_CODE;
    }

    sockaddr_in serverAddr = {};
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_addr.s_addr = htonl(INADDR_ANY);
    serverAddr.sin_port = htons(SERVER_PORT);

    const sockaddr* const bindAddr = reinterpret_cast< const sockaddr* >(&serverAddr);
    const int addrLen = static_cast< int >(sizeof(serverAddr));
    if (bind(serverSocket.get(), bindAddr, addrLen) == SOCKET_ERROR) {
      std::cerr << "Failed to bind socket: " << WSAGetLastError() << '\n';
      return EXIT_RUNTIME_ERROR_CODE;
    }

    if (listen(serverSocket.get(), LISTEN_BACKLOG) == SOCKET_ERROR) {
      std::cerr << "Failed to listen on socket: " << WSAGetLastError() << '\n';
      return EXIT_RUNTIME_ERROR_CODE;
    }

    while (true) {
      const UniqueSocket clientSocket(accept(serverSocket.get(), nullptr, nullptr));
      if (!clientSocket.isValid()) {
        std::cerr << "Accept failed: " << WSAGetLastError() << '\n';
        return EXIT_RUNTIME_ERROR_CODE;
      }

      char fileNameBuffer[MAX_NAME_BUFFER_SIZE] = {};
      int errorCode = 0;
      const size_t nameBytesRead = readLoop(
          errorCode,
          clientSocket.get(),
          fileNameBuffer,
          MAX_NAME_LENGTH
      );
      if (nameBytesRead != MAX_NAME_LENGTH) {
        std::cerr << "Failed to read requested file name: " << errorCode << '\n';
        continue;
      }

      const HANDLE rawSourceFile = CreateFileA(
          fileNameBuffer,
          GENERIC_READ,
          FILE_SHARE_READ,
          nullptr,
          OPEN_EXISTING,
          FILE_FLAG_SEQUENTIAL_SCAN,
          nullptr
      );
      const UniqueHandle sourceFile(rawSourceFile);
      if (!sourceFile.isValid()) {
        std::cerr << "Failed to open requested file: " << GetLastError() << '\n';
        continue;
      }

      if (!sendFileZeroCopy(errorCode, clientSocket.get(), sourceFile.get())) {
        std::cerr << "TransmitFile failed: " << errorCode << '\n';
        continue;
      }
    }
  } catch (const std::exception& ex) {
    std::cerr << "Fatal error: " << ex.what() << '\n';
    return EXIT_RUNTIME_ERROR_CODE;
  }

  return EXIT_SUCCESS_CODE;
}