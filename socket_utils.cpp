#include "socket_utils.hpp"

#include <stdexcept>
#include <vector>

#include <mswsock.h>

WsaSession::WsaSession():
  initialized_(false)
{
  const BYTE winsockMajorVersion = 2;
  const BYTE winsockMinorVersion = 2;
  const unsigned int bitsPerByte = 8;
  const WORD versionRequested = static_cast< WORD >(
      (static_cast< unsigned int >(winsockMinorVersion) << bitsPerByte)
      | static_cast< unsigned int >(winsockMajorVersion)
  );
  WSADATA wsaData = {};
  const int startupResult = WSAStartup(versionRequested, &wsaData);
  if (startupResult != 0) {
    throw std::runtime_error("WSAStartup failed");
  }
  initialized_ = true;
}

WsaSession::~WsaSession()
{
  if (initialized_) {
    WSACleanup();
  }
}

UniqueSocket::UniqueSocket():
  socket_(static_cast< SOCKET >(~0))
{}

UniqueSocket::UniqueSocket(const SOCKET sock):
  socket_(sock)
{}

UniqueSocket::~UniqueSocket()
{
  if (isValid()) {
    closesocket(socket_);
  }
}

SOCKET UniqueSocket::get() const noexcept
{
  return socket_;
}

bool UniqueSocket::isValid() const noexcept
{
  const SOCKET invalidSocketValue = static_cast< SOCKET >(~0);
  return socket_ != invalidSocketValue;
}

UniqueHandle::UniqueHandle():
  handle_(nullptr)
{}

UniqueHandle::UniqueHandle(const HANDLE handle):
  handle_(handle)
{}

UniqueHandle::~UniqueHandle()
{
  if (isValid()) {
    CloseHandle(handle_);
  }
}

HANDLE UniqueHandle::get() const noexcept
{
  return handle_;
}

bool UniqueHandle::isValid() const noexcept
{
  const HANDLE invalidHandleValue = reinterpret_cast< HANDLE >(static_cast< intptr_t >(-1));
  return (handle_ != nullptr) && (handle_ != invalidHandleValue);
}

size_t readLoop(int& errorCode, const SOCKET sock, char* const buffer, const size_t byteCount)
{
  size_t totalRead = 0;
  while (totalRead < byteCount) {
    const int remaining = static_cast< int >(byteCount - totalRead);
    const int received = recv(sock, buffer + totalRead, remaining, 0);
    if (received <= 0) {
      errorCode = (received < 0) ? WSAGetLastError() : 0;
      break;
    }
    totalRead += static_cast< size_t >(received);
  }
  return totalRead;
}

size_t writeLoop(int& errorCode, const SOCKET sock, const char* const buffer, const size_t byteCount)
{
  size_t totalSent = 0;
  while (totalSent < byteCount) {
    const int remaining = static_cast< int >(byteCount - totalSent);
    const int sent = send(sock, buffer + totalSent, remaining, 0);
    if (sent <= 0) {
      errorCode = (sent < 0) ? WSAGetLastError() : 0;
      break;
    }
    totalSent += static_cast< size_t >(sent);
  }
  return totalSent;
}

bool sendFileZeroCopy(int& errorCode, const SOCKET sock, const HANDLE fileHandle)
{
  const BOOL result = TransmitFile(sock, fileHandle, 0, 0, nullptr, nullptr, 0);
  if (result == FALSE) {
    errorCode = WSAGetLastError();
    return false;
  }
  errorCode = 0;
  return true;
}

size_t receiveFile(int& errorCode, const SOCKET sock, const HANDLE fileHandle)
{
  std::vector< char > buffer(CHUNK_BUFFER_SIZE, 0);
  size_t totalWritten = 0;
  while (true) {
    const int received = recv(sock, buffer.data(), static_cast< int >(buffer.size()), 0);
    if (received < 0) {
      errorCode = WSAGetLastError();
      return totalWritten;
    }
    if (received == 0) {
      errorCode = 0;
      return totalWritten;
    }
    DWORD bytesWritten = 0;
    const DWORD bytesToWrite = static_cast< DWORD >(received);
    const BOOL writeOk = WriteFile(fileHandle, buffer.data(), bytesToWrite, &bytesWritten, nullptr);
    if ((writeOk == FALSE) || (bytesWritten != bytesToWrite)) {
      errorCode = static_cast< int >(GetLastError());
      return totalWritten;
    }
    totalWritten += static_cast< size_t >(bytesWritten);
  }
}