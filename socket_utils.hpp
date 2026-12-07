#ifndef SOCKET_UTILS_HPP
#define SOCKET_UTILS_HPP

#include <cstddef>

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif

#include <winsock2.h>
#include <windows.h>

const size_t MAX_NAME_BUFFER_SIZE = 64;
const size_t MAX_NAME_LENGTH = 63;
const size_t CHUNK_BUFFER_SIZE = 65536;
const int LISTEN_BACKLOG = 100;
const unsigned short SERVER_PORT = 8080;
const char* const SERVER_IP = "127.0.0.1";

const int EXIT_SUCCESS_CODE = 0;
const int EXIT_INVALID_ARGS_CODE = 1;
const int EXIT_RUNTIME_ERROR_CODE = 2;

class WsaSession
{
public:
  WsaSession();
  WsaSession(const WsaSession& other) = delete;
  ~WsaSession();

  WsaSession& operator=(const WsaSession& other) = delete;

private:
  bool initialized_;
};

class UniqueSocket
{
public:
  UniqueSocket();
  UniqueSocket(const UniqueSocket& other) = delete;
  explicit UniqueSocket(SOCKET sock);
  ~UniqueSocket();

  UniqueSocket& operator=(const UniqueSocket& other) = delete;

  SOCKET get() const noexcept;
  bool isValid() const noexcept;

private:
  SOCKET socket_;
};

class UniqueHandle
{
public:
  UniqueHandle();
  UniqueHandle(const UniqueHandle& other) = delete;
  explicit UniqueHandle(HANDLE handle);
  ~UniqueHandle();

  UniqueHandle& operator=(const UniqueHandle& other) = delete;

  HANDLE get() const noexcept;
  bool isValid() const noexcept;

private:
  HANDLE handle_;
};

size_t readLoop(int& errorCode, SOCKET sock, char* buffer, size_t byteCount);
size_t writeLoop(int& errorCode, SOCKET sock, const char* buffer, size_t byteCount);
bool sendFileZeroCopy(int& errorCode, SOCKET sock, HANDLE fileHandle);
size_t receiveFile(int& errorCode, SOCKET sock, HANDLE fileHandle);

#endif