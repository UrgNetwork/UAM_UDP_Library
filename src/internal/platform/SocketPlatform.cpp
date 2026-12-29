#include "internal/platform/SocketPlatform.h"
#include "internal/diagnostics/ConsoleError.h"

#include <inttypes.h>
#include <stdio.h>
#include <limits>

#if defined(_WIN32)
#include <winsock2.h>
#include <ws2tcpip.h>
#else // _WIN32
#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <unistd.h>
#endif // _WIN32

namespace UamUdpLib
{
namespace Internal
{
namespace
{

/// \~japanese
/// \brief ログに表示する処理名を返す。文字列はプログラムが終わるまで使える。
/// \param c_operation 処理の種類。
/// \return プログラム終了まで変わらない処理名。
/// \~english
/// \brief Return the operation name used in logs; the text stays valid until the program exits.
/// \param c_operation Type of operation.
/// \return Operation name that stays unchanged until program exit.
/// \~
const char *GetOperationName(const SOCKET_OPERATION_T c_operation) noexcept
{
    const char *cp_name = "none";
    switch (c_operation) {
    case SOCKET_OPERATION_T::NONE:
        break;
    case SOCKET_OPERATION_T::OPEN:
        cp_name = "open";
        break;
    case SOCKET_OPERATION_T::WAIT:
        cp_name = "select";
        break;
    case SOCKET_OPERATION_T::RECEIVE:
        cp_name = "recvfrom";
        break;
    case SOCKET_OPERATION_T::SEND:
        cp_name = "sendto";
        break;
    case SOCKET_OPERATION_T::CLOSE:
        cp_name = "close";
        break;
    default:
        cp_name = "unknown";
        break;
    }
    return cp_name;
}

/// \~japanese
/// \brief 設定が有効ならAPI名・処理・結果・OSエラー番号をJSONの1行にまとめてstderrへ書く。書込みに失敗しても、追加のログは出さない。
/// \param cp_api API名の文字列。呼出し中は有効であること。NULLならunknownと記録する。
/// \param c_operation 処理の種類。
/// \param c_nativeError OSエラー番号。0はOS番号なし。
/// \param c_status 操作の結果。
/// \~english
/// \brief When enabled, write the API name, operation, result, and OS error code as one JSON line to stderr. If writing fails, do not write another log.
/// \param cp_api API name, valid during the call; NULL is recorded as unknown.
/// \param c_operation Type of operation.
/// \param c_nativeError OS error number; zero means no OS code.
/// \param c_status Operation result.
/// \~
void LogPlatformError(const char *cp_api,
                      const SOCKET_OPERATION_T c_operation,
                      const int32_t c_nativeError,
                      const SOCKET_IO_STATUS_T c_status) noexcept
{
#if UAM_ENABLE_CONSOLE_ERRORS
    const char *cp_checkedApi = cp_api;
    if (cp_checkedApi == nullptr) {
        cp_checkedApi = "unknown";
    }
    static_cast<void>(
        fprintf(stderr,
                "{\"component\":\"SocketPlatform\",\"operation\":\"%s\",\"api\":\"%s\","
                "\"nativeError\":%" PRId32 ",\"classification\":%" PRIu32 "}\n",
                GetOperationName(c_operation), cp_checkedApi, c_nativeError,
                static_cast<uint32_t>(c_status)));
#else  // UAM_ENABLE_CONSOLE_ERRORS
    static_cast<void>(cp_api);
    static_cast<void>(c_operation);
    static_cast<void>(c_nativeError);
    static_cast<void>(c_status);
#endif // UAM_ENABLE_CONSOLE_ERRORS
}

/// \~japanese
/// \brief 直前のソケットOSエラーを取得する。他のOS操作前に呼び出す。
/// \return プラットフォーム固有エラー番号。
/// \~english
/// \brief Capture the last socket OS error before any other OS operation.
/// \return Platform-specific error code.
/// \~
int32_t GetNativeError(void) noexcept
{
#if defined(_WIN32)
    return static_cast<int32_t>(WSAGetLastError());
#else  // _WIN32
    return static_cast<int32_t>(errno);
#endif // _WIN32
}

/// \~japanese
/// \brief 直前のOSエラー番号を取得し、結果を決めて必要なログを書く。失敗したOS操作の直後に呼ぶ。
/// \param cp_api API名の文字列。呼出し中は有効であること。NULLも可。
/// \param c_operation 処理の種類。
/// \return サイズ0の失敗結果。送信失敗は一時的なものもすべて記録する。
/// \~english
/// \brief Capture the last OS error code, decide the result, and write any required log. Call immediately after the failed OS operation.
/// \param cp_api API name, valid during the call; NULL is allowed.
/// \param c_operation Type of operation.
/// \return Failure result with zero size; all send failures, including transient ones, are logged.
/// \~
SOCKET_IO_RESULT_T MakeFailure(const char *cp_api, const SOCKET_OPERATION_T c_operation) noexcept
{
    const int32_t c_nativeError = GetNativeError();
    const SOCKET_IO_STATUS_T c_status = ClassifySocketError(c_operation, c_nativeError);
    if ((c_operation == SOCKET_OPERATION_T::SEND) ||
        ((c_status != SOCKET_IO_STATUS_T::NO_PACKET) &&
         (c_status != SOCKET_IO_STATUS_T::INTERRUPTED))) {
        LogPlatformError(cp_api, c_operation, c_nativeError, c_status);
    }
    return SOCKET_IO_RESULT_T{c_status, 0U, c_nativeError};
}

/// \~japanese
/// \brief 引数や状態の誤りなど、OSを呼ぶ前に見つかった失敗をログへ書く。
/// \param cp_api API名の文字列。呼出し中は有効であること。NULLも可。
/// \param c_operation 処理の種類。
/// \param c_status 操作の結果。
/// \return サイズとOS番号が0の失敗結果。
/// \~english
/// \brief Log a failure found before calling the OS, such as an invalid argument or state.
/// \param cp_api API name, valid during the call; NULL is allowed.
/// \param c_operation Type of operation.
/// \param c_status Operation result.
/// \return Failure result with zero size and OS code.
/// \~
SOCKET_IO_RESULT_T MakeContractFailure(const char *cp_api,
                                       const SOCKET_OPERATION_T c_operation,
                                       const SOCKET_IO_STATUS_T c_status) noexcept
{
    LogPlatformError(cp_api, c_operation, 0, c_status);
    return SOCKET_IO_RESULT_T{c_status, 0U, 0};
}

} // namespace

void LogSocketError(const SOCKET_OPERATION_T c_operation,
                    const int32_t c_nativeError,
                    const SOCKET_IO_STATUS_T c_status) noexcept
{
    LogPlatformError(GetOperationName(c_operation), c_operation, c_nativeError, c_status);
}

SOCKET_IO_STATUS_T ClassifySocketError(const SOCKET_OPERATION_T c_operation,
                                       const int32_t c_nativeError) noexcept
{
#if defined(_WIN32)
    if (c_nativeError == WSAEWOULDBLOCK) {
        return SOCKET_IO_STATUS_T::NO_PACKET;
    }
    if (c_nativeError == WSAEINTR) {
        return SOCKET_IO_STATUS_T::INTERRUPTED;
    }
    if ((c_nativeError == WSAEBADF) || (c_nativeError == WSAENOTSOCK) ||
        (c_nativeError == WSAESHUTDOWN) || (c_nativeError == WSANOTINITIALISED)) {
        return SOCKET_IO_STATUS_T::FATAL_FAILURE;
    }
    // \~japanese ICMPによるCONNRESETや宛先へ届かないエラーの後も、今は通信を続ける。実センサで扱いを確認するためログを残す。
    // \~english For now, continue after ICMP-related CONNRESET or an unreachable destination. Keep a log to check this handling with a real sensor.
    if ((c_nativeError == WSAECONNRESET) || (c_nativeError == WSAECONNREFUSED) ||
        (c_nativeError == WSAENETDOWN) || (c_nativeError == WSAENETUNREACH) ||
        (c_nativeError == WSAEHOSTUNREACH) || (c_nativeError == WSAENOBUFS) ||
        (c_nativeError == WSAETIMEDOUT) || (c_nativeError == WSAENETRESET)) {
        return SOCKET_IO_STATUS_T::TRANSIENT_FAILURE;
    }
    if ((c_nativeError == WSAEMSGSIZE) || (c_nativeError == WSAEACCES) ||
        (c_nativeError == WSAEADDRINUSE) || (c_nativeError == WSAEADDRNOTAVAIL)) {
        return SOCKET_IO_STATUS_T::OPERATION_FAILURE;
    }
#else  // _WIN32
    if ((c_nativeError == EAGAIN) || (c_nativeError == EWOULDBLOCK)) {
        return SOCKET_IO_STATUS_T::NO_PACKET;
    }
    if (c_nativeError == EINTR) {
        return SOCKET_IO_STATUS_T::INTERRUPTED;
    }
    if ((c_nativeError == EBADF) || (c_nativeError == ENOTSOCK)) {
        return SOCKET_IO_STATUS_T::FATAL_FAILURE;
    }
    // \~japanese 一時的なネットワークエラーではソケットを作り直さず、再び受信を待つ。
    // \~english After a temporary network error, wait for data again without recreating the socket.
    if ((c_nativeError == ECONNRESET) || (c_nativeError == ECONNREFUSED) ||
        (c_nativeError == ENETDOWN) || (c_nativeError == ENETUNREACH) ||
        (c_nativeError == EHOSTUNREACH) || (c_nativeError == ENOBUFS) ||
        (c_nativeError == ENOMEM) || (c_nativeError == ETIMEDOUT) || (c_nativeError == ENETRESET)) {
        return SOCKET_IO_STATUS_T::TRANSIENT_FAILURE;
    }
    if ((c_nativeError == EMSGSIZE) || (c_nativeError == EACCES) || (c_nativeError == EADDRINUSE) ||
        (c_nativeError == EADDRNOTAVAIL)) {
        return SOCKET_IO_STATUS_T::OPERATION_FAILURE;
    }
#endif // _WIN32
    // \~japanese 未知の送信エラーはその送信だけ失敗にする。未知の待機・受信エラーでは、続行できるか判断できないため通信を止める。
    // \~english An unknown send error fails only that send. Stop communication on unknown wait/receive errors because safe continuation cannot be determined.
    if ((c_operation == SOCKET_OPERATION_T::WAIT) || (c_operation == SOCKET_OPERATION_T::RECEIVE)) {
        return SOCKET_IO_STATUS_T::FATAL_FAILURE;
    }
    return SOCKET_IO_STATUS_T::OPERATION_FAILURE;
}

SOCKET_OPEN_RESULT_T SocketPlatform::OpenNative(const char *cp_sensorIp,
                                                const uint16_t c_localPort) noexcept
{
    if (IsOpen() || (cp_sensorIp == nullptr) || (static_cast<uint32_t>(c_localPort) < 1024U)) {
        static_cast<void>(MakeContractFailure("Open.arguments", SOCKET_OPERATION_T::OPEN,
                                              SOCKET_IO_STATUS_T::OPERATION_FAILURE));
        return SOCKET_OPEN_RESULT_T::OPERATION_FAILURE;
    }
#if defined(_WIN32)
    // \~japanese この本体でWSAStartupに成功したら、後でWSACleanupを1回呼ぶ。他のソケットの通信初期化を勝手に終わらせないため。
    // \~english Match this object's successful WSAStartup with one later WSACleanup, so another socket's networking initialization is not ended early.
    WSADATA startupData{};
    const int32_t c_startupResult = static_cast<int32_t>(WSAStartup(MAKEWORD(2, 2), &startupData));
    if (c_startupResult != 0) {
        LogPlatformError("WSAStartup", SOCKET_OPERATION_T::OPEN, c_startupResult,
                         SOCKET_IO_STATUS_T::OPERATION_FAILURE);
        return SOCKET_OPEN_RESULT_T::OPERATION_FAILURE;
    }
    m_hasStartup = true;
#endif // _WIN32
    in_addr sensorAddress{};
    // \~japanese inet_ptonはIPv4文字列をネットワークバイト順の整数に変換する。失敗時は0、エラー時は-1を返す。
    // \~english inet_pton converts an IPv4 text string to a network byte order
    const int32_t c_parseResult =
        static_cast<int32_t>(inet_pton(AF_INET, cp_sensorIp, &sensorAddress));
    if (c_parseResult != 1) {
        int32_t nativeError = 0;
        if (c_parseResult < 0) {
            nativeError = GetNativeError();
        }
        LogPlatformError("inet_pton", SOCKET_OPERATION_T::OPEN, nativeError,
                         SOCKET_IO_STATUS_T::OPERATION_FAILURE);
        Close();
        return SOCKET_OPEN_RESULT_T::INVALID_ARGUMENT;
    }
    // \~japanese 先頭バイトが0の予約範囲と、224以上のアドレスを引数エラーとする。
    // \~english Reject the reserved range starting with 0 and the multicast range starting with 224 through 255.
    const uint32_t c_hostAddress = static_cast<uint32_t>(ntohl(sensorAddress.s_addr));
    if (((c_hostAddress & 0xFF000000U) == 0U) || (c_hostAddress >= 0xE0000000U)) {
        static_cast<void>(MakeContractFailure("Open.unicast", SOCKET_OPERATION_T::OPEN,
                                              SOCKET_IO_STATUS_T::OPERATION_FAILURE));
        Close();
        return SOCKET_OPEN_RESULT_T::INVALID_ARGUMENT;
    }
#if defined(_WIN32)
    m_handle = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
#else  // _WIN32
    m_handle = static_cast<int32_t>(socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP));
#endif // _WIN32
    if (!IsOpen()) {
        return HandleOpenFailure("socket");
    }
#if defined(_WIN32)
    // \~japanese Windowsでは他のソケットに同じポートを使わせない。受信データが別のソケットへ届くのを防ぐため。
    // \~english On Windows, prevent other sockets from using the same port so received data cannot go to the wrong socket.
    const int32_t c_exclusive = 1;
    if (setsockopt(m_handle, SOL_SOCKET, SO_EXCLUSIVEADDRUSE,
                   reinterpret_cast<const char *>(&c_exclusive),
                   static_cast<int32_t>(sizeof(c_exclusive))) != 0) {
        return HandleOpenFailure("setsockopt.SO_EXCLUSIVEADDRUSE");
    }
#else  // _WIN32
    // \~japanese selectで扱える範囲を超えるソケット番号は使わない。FD_SETが配列の外へ書き込むのを防ぐため。
    // \~english Reject socket numbers outside select's supported range so FD_SET cannot write past its array.
    if (m_handle >= static_cast<int32_t>(FD_SETSIZE)) {
        static_cast<void>(MakeContractFailure("Open.FD_SETSIZE", SOCKET_OPERATION_T::OPEN,
                                              SOCKET_IO_STATUS_T::OPERATION_FAILURE));
        Close();
        return SOCKET_OPEN_RESULT_T::OPERATION_FAILURE;
    }
#endif // _WIN32
    sockaddr_in localAddress{};
    localAddress.sin_family = static_cast<decltype(localAddress.sin_family)>(AF_INET);
    localAddress.sin_addr.s_addr =
        static_cast<decltype(localAddress.sin_addr.s_addr)>(htonl(INADDR_ANY));
    localAddress.sin_port = htons(c_localPort);
#if defined(_WIN32)
    const int32_t c_bindResult =
        static_cast<int32_t>(bind(m_handle, reinterpret_cast<const sockaddr *>(&localAddress),
                                  static_cast<int32_t>(sizeof(localAddress))));
#else  // _WIN32
    const int32_t c_bindResult =
        static_cast<int32_t>(bind(m_handle, reinterpret_cast<const sockaddr *>(&localAddress),
                                  static_cast<socklen_t>(sizeof(localAddress))));
#endif // _WIN32
    if (c_bindResult != 0) {
        return HandleOpenFailure("bind");
    }
#if defined(_WIN32)
    // \~japanese u_longはWinsock APIが要求する型であり、アプリケーション整数には使用しない。
    // \~english u_long is required by the Winsock API and is not used for application integers.
    u_long nonblocking = 1UL;
    const int32_t c_modeResult =
        static_cast<int32_t>(ioctlsocket(m_handle, static_cast<int32_t>(FIONBIO), &nonblocking));
#else  // _WIN32
    const int32_t c_flags = static_cast<int32_t>(fcntl(m_handle, F_GETFL, 0));
    if (c_flags < 0) {
        return HandleOpenFailure("fcntl.F_GETFL");
    }
    const uint32_t c_nonblockingFlags =
        static_cast<uint32_t>(c_flags) | static_cast<uint32_t>(O_NONBLOCK);
    const int32_t c_modeResult =
        static_cast<int32_t>(fcntl(m_handle, F_SETFL, static_cast<int32_t>(c_nonblockingFlags)));
#endif // _WIN32
    if (c_modeResult != 0) {
        return HandleOpenFailure("setNonblocking");
    }
    m_sensorAddress.m_networkValue = static_cast<uint32_t>(sensorAddress.s_addr);
    return SOCKET_OPEN_RESULT_T::SUCCESS;
}

SOCKET_IO_RESULT_T SocketPlatform::WaitReadableNative(const int32_t c_timeoutMs)
{
    if (!IsOpen()) {
        return MakeContractFailure("select.closed", SOCKET_OPERATION_T::WAIT,
                                   SOCKET_IO_STATUS_T::FATAL_FAILURE);
    }
    // \~japanese selectは待機時間を書き換えるため毎回作る。OSごとのフィールド型に収まることを確認してから変換する。
    // \~english Recreate the wait time for each select call, which may modify it. Check each OS field range before conversion.
    fd_set readSet{};
    FD_ZERO(&readSet);
    timeval waitTime{};
    // \~japanese 負値はnullptrで無期限に待つ。正値だけをtimevalへ変換する。
    // \~english Wait indefinitely with nullptr for negative values; convert only positive values to timeval.
    timeval *p_waitTime = nullptr;
    if (c_timeoutMs > 0) {
        const uint32_t c_seconds = static_cast<uint32_t>(c_timeoutMs) / 1000U;
        const uint32_t c_microseconds = (static_cast<uint32_t>(c_timeoutMs) % 1000U) * 1000U;
        if ((static_cast<uint64_t>(c_seconds) >
             static_cast<uint64_t>((std::numeric_limits<decltype(waitTime.tv_sec)>::max)())) ||
            (static_cast<uint64_t>(c_microseconds) >
             static_cast<uint64_t>((std::numeric_limits<decltype(waitTime.tv_usec)>::max)()))) {
            return MakeContractFailure("select.timeout.range", SOCKET_OPERATION_T::WAIT,
                                       SOCKET_IO_STATUS_T::OPERATION_FAILURE);
        }
        waitTime.tv_sec = static_cast<decltype(waitTime.tv_sec)>(c_seconds);
        waitTime.tv_usec = static_cast<decltype(waitTime.tv_usec)>(c_microseconds);
        p_waitTime = &waitTime;
    }
#if defined(_WIN32)
    FD_SET(m_handle, &readSet);
    const int32_t c_selected =
        static_cast<int32_t>(select(0, &readSet, nullptr, nullptr, p_waitTime));
#else  // _WIN32
    FD_SET(m_handle, &readSet);
    const int32_t c_selected =
        static_cast<int32_t>(select(m_handle + 1, &readSet, nullptr, nullptr, p_waitTime));
#endif // _WIN32
    if (c_selected < 0) {
        // \~japanese selectの失敗は、割り込みや一時的なエラーも含めてすべて失敗として扱う。通信を続けるか判断できないため。
        // \~english Treat all select failures, including interrupts and transient errors, as failures because
        return MakeFailure("select", SOCKET_OPERATION_T::WAIT);
    }
    if (c_selected == 0) {
        return SOCKET_IO_RESULT_T{SOCKET_IO_STATUS_T::WAIT_EXPIRED, 0U, 0};
    }
    return SOCKET_IO_RESULT_T{SOCKET_IO_STATUS_T::SUCCESS, 0U, 0};
}

SOCKET_IO_RESULT_T SocketPlatform::ReceiveOnceNative(uint8_t *p_data,
                                                     const uint32_t c_capacity,
                                                     IPV4_ADDRESS_T *p_source) noexcept
{
    if (!IsOpen()) {
        return MakeContractFailure("recvfrom.closed", SOCKET_OPERATION_T::RECEIVE,
                                   SOCKET_IO_STATUS_T::FATAL_FAILURE);
    }
    if ((p_data == nullptr) || (p_source == nullptr) || (c_capacity < c_maxDatagramSize)) {
        return MakeContractFailure("recvfrom.arguments", SOCKET_OPERATION_T::RECEIVE,
                                   SOCKET_IO_STATUS_T::OPERATION_FAILURE);
    }
    // \~japanese 最大サイズのUDPデータが入る受信領域を要求する。POSIXのrecvfromでデータが途中までしか入らない事態を防ぐため。
    // \~english Require enough storage for the largest IPv4 UDP datagram so POSIX recvfrom cannot truncate the data.
    sockaddr_in sourceAddress{};
#if defined(_WIN32)
    int32_t sourceSize = static_cast<int32_t>(sizeof(sourceAddress));
    const int32_t c_received = static_cast<int32_t>(recvfrom(
        m_handle, reinterpret_cast<char *>(p_data), static_cast<int32_t>(c_maxDatagramSize), 0,
        reinterpret_cast<sockaddr *>(&sourceAddress), &sourceSize));
#else  // _WIN32
    socklen_t sourceSize = static_cast<socklen_t>(sizeof(sourceAddress));
    const int64_t c_received =
        static_cast<int64_t>(recvfrom(m_handle, p_data, static_cast<size_t>(c_maxDatagramSize), 0,
                                      reinterpret_cast<sockaddr *>(&sourceAddress), &sourceSize));
#endif // _WIN32
    if (c_received < 0) {
        return MakeFailure("recvfrom", SOCKET_OPERATION_T::RECEIVE);
    }
    if ((static_cast<int32_t>(sourceAddress.sin_family) != AF_INET) ||
        (sourceSize < static_cast<decltype(sourceSize)>(sizeof(sourceAddress)))) {
        return MakeContractFailure("recvfrom.source", SOCKET_OPERATION_T::RECEIVE,
                                   SOCKET_IO_STATUS_T::OPERATION_FAILURE);
    }
    p_source->m_networkValue = static_cast<uint32_t>(sourceAddress.sin_addr.s_addr);
    return SOCKET_IO_RESULT_T{SOCKET_IO_STATUS_T::SUCCESS, static_cast<uint32_t>(c_received), 0};
}

SOCKET_IO_RESULT_T SocketPlatform::SendOnceNative(const uint8_t *cp_data, const uint32_t c_size)
{
    if (!IsOpen()) {
        return MakeContractFailure("sendto.closed", SOCKET_OPERATION_T::SEND,
                                   SOCKET_IO_STATUS_T::FATAL_FAILURE);
    }
    if ((cp_data == nullptr) || (c_size > c_maxDatagramSize)) {
        return MakeContractFailure("sendto.arguments", SOCKET_OPERATION_T::SEND,
                                   SOCKET_IO_STATUS_T::OPERATION_FAILURE);
    }
    sockaddr_in destination{};
    destination.sin_family = AF_INET;
    destination.sin_addr.s_addr = m_sensorAddress.m_networkValue;
    destination.sin_port = htons(c_sensorPort);
    // \~japanese 送信は1回だけ。今すぐ送れない場合、割り込まれた場合、一部しか送れない場合も、再送せず失敗を返す。
    // \~english Send once only. Return failure without retrying if sending would block, is interrupted, or sends only part of the data.
#if defined(_WIN32)
    const int32_t c_sent = static_cast<int32_t>(
        sendto(m_handle, reinterpret_cast<const char *>(cp_data), static_cast<int32_t>(c_size), 0,
               reinterpret_cast<const sockaddr *>(&destination),
               static_cast<int32_t>(sizeof(destination))));
#else  // _WIN32
    const int64_t c_sent =
        static_cast<int64_t>(sendto(m_handle, cp_data, static_cast<size_t>(c_size), 0,
                                    reinterpret_cast<const sockaddr *>(&destination),
                                    static_cast<socklen_t>(sizeof(destination))));
#endif // _WIN32
    if (c_sent < 0) {
        return MakeFailure("sendto", SOCKET_OPERATION_T::SEND);
    }
    if (static_cast<uint32_t>(c_sent) != c_size) {
        return MakeContractFailure("sendto.partial", SOCKET_OPERATION_T::SEND,
                                   SOCKET_IO_STATUS_T::OPERATION_FAILURE);
    }
    return SOCKET_IO_RESULT_T{SOCKET_IO_STATUS_T::SUCCESS, c_size, 0};
}

bool SocketPlatform::CloseNative(void) noexcept
{
    if (IsOpen()) {
#if defined(_WIN32)
        const int32_t c_closeResult = static_cast<int32_t>(closesocket(m_handle));
#else  // _WIN32
        const int32_t c_closeResult = static_cast<int32_t>(close(m_handle));
#endif // _WIN32
        if (c_closeResult != 0) {
            static_cast<void>(MakeFailure("close", SOCKET_OPERATION_T::CLOSE));
            return false;
        }
        // \~japanese Linuxではcloseが割り込まれても、同じ番号が別のソケットで使われる場合がある。そのソケットを誤って閉じないよう呼び直さない。
        // \~english Linux may reuse the number even if close is interrupted. Do not retry, because that could close a different socket.
#if defined(_WIN32)
        m_handle = INVALID_SOCKET;
#else  // _WIN32
        m_handle = -1;
#endif // _WIN32
    }
#if defined(_WIN32)
    if (m_hasStartup) {
        const int32_t c_cleanupResult = static_cast<int32_t>(WSACleanup());
        if (c_cleanupResult != 0) {
            static_cast<void>(MakeFailure("WSACleanup", SOCKET_OPERATION_T::CLOSE));
            return false;
        }
        m_hasStartup = false;
    }
#endif // _WIN32
    m_sensorAddress = IPV4_ADDRESS_T{};
    return true;
}

bool SocketPlatform::IsNativeOpen(void) const noexcept
{
#if defined(_WIN32)
    return m_handle != INVALID_SOCKET;
#else  // _WIN32
    return m_handle >= 0;
#endif // _WIN32
}

IPV4_ADDRESS_T SocketPlatform::GetNativeSensorAddress(void) const noexcept
{
    return m_sensorAddress;
}

SOCKET_OPEN_RESULT_T SocketPlatform::HandleOpenFailure(const char *cp_api) noexcept
{
    static_cast<void>(MakeFailure(cp_api, SOCKET_OPERATION_T::OPEN));
    Close();
    return SOCKET_OPEN_RESULT_T::OPERATION_FAILURE;
}

} // namespace Internal
} // namespace UamUdpLib
