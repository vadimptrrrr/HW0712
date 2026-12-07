#include <cstring>
#include <iostream>
#include <stdexcept>

#include <ws2tcpip.h>

#include "socket_utils.hpp"

int main(const int argc, const char* const* const argv)
{
  const int expectedArgCount = 3;
  if (argc != expectedArgCount) {
    std::cerr << "Usage: " << argv[0] << " <remote_file_name> <local_file_path>\n";
    return EXIT_INVALID_ARGS_CODE;
  }

  try {
    const WsaSession wsaSession;
    const UniqueSocket clientSocket(socket(AF_INET, SOCK_STREAM, IPPROTO_TCP));
    if (!clientSocket.isValid()) {
      std::cerr << "Failed to create client socket: " << WSAGetLastError() << '\n';
      return EXIT_RUNTIME_ERROR_CODE;
    }

    sockaddr_in serverAddr = {};
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(SERVER_PORT);
    const int ptonResult = inet_pton(AF_INET, SERVER_IP, &serverAddr.sin_addr);
    if (ptonResult <= 0) {
      std::cerr << "Invalid server IP address\n";
      return EXIT_INVALID_ARGS_CODE;
    }

    const sockaddr* const connectAddr = reinterpret_cast< const sockaddr* >(&serverAddr);
    const int addrLen = static_cast< int >(sizeof(serverAddr));
    if (connect(clientSocket.get(), connectAddr, addrLen) == SOCKET_ERROR) {
      std::cerr << "Failed to connect to server: " << WSAGetLastError() << '\n';
      return EXIT_RUNTIME_ERROR_CODE;
    }

    char fileNameBuffer[MAX_NAME_BUFFER_SIZE] = {};
    std::strncpy(fileNameBuffer, argv[1], MAX_NAME_LENGTH);

    int errorCode = 0;
    const size_t nameBytesSent = writeLoop(
        errorCode,
        clientSocket.get(),
        fileNameBuffer,
        MAX_NAME_LENGTH
    );
    if (nameBytesSent != MAX_NAME_LENGTH) {
      std::cerr << "Failed to send file name request: " << errorCode << '\n';
      return EXIT_RUNTIME_ERROR_CODE;
    }

    const HANDLE rawOutFile = CreateFileA(
        argv[2],
        GENERIC_WRITE,
        0,
        nullptr,
        CREATE_ALWAYS,
        FILE_ATTRIBUTE_NORMAL,
        nullptr
    );
    const UniqueHandle destFile(rawOutFile);
    if (!destFile.isValid()) {
      std::cerr << "Failed to create output file: " << GetLastError() << '\n';
      return EXIT_RUNTIME_ERROR_CODE;
    }

    receiveFile(errorCode, clientSocket.get(), destFile.get());
    if (errorCode != 0) {
      std::cerr << "Error while receiving file data: " << errorCode << '\n';
      return EXIT_RUNTIME_ERROR_CODE;
    }
  } catch (const std::exception& ex) {
    std::cerr << "Fatal error: " << ex.what() << '\n';
    return EXIT_RUNTIME_ERROR_CODE;
  }

  return EXIT_SUCCESS_CODE;
}