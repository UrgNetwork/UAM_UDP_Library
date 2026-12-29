#ifndef UAM_UDP_LIBRARY_SRC_INTERNAL_TRANSPORT_UDP_TYPES_H // UAM_UDP_LIBRARY_SRC_INTERNAL_TRANSPORT_UDP_TYPES_H
#define UAM_UDP_LIBRARY_SRC_INTERNAL_TRANSPORT_UDP_TYPES_H

#include <stdint.h>
#include <stdbool.h>

namespace UamUdpLib
{
namespace Internal
{

/// \~japanese 1件のIPv4 UDPデータとして送受信できる最大バイト数。
/// \~english Maximum bytes of data in one IPv4 UDP datagram.
/// \~
const uint32_t c_maxDatagramSize = 65507U;

/// \~japanese センサの固定UDPポート。
/// \~english Fixed sensor UDP port.
/// \~
const uint16_t c_sensorPort = 10940U;

/// \~japanese ソケットを開いた結果。INVALID_ARGUMENTは宛先IPv4の変換失敗または許可範囲外を表す。
/// \~english Socket open result. INVALID_ARGUMENT means destination IPv4 conversion failed or the address was outside the allowed range.
/// \~
enum class SOCKET_OPEN_RESULT_T : uint8_t { SUCCESS, INVALID_ARGUMENT, OPERATION_FAILURE };

/// \~japanese ソケット操作の結果。WAIT_EXPIREDは受信待ちのタイムアウトを表す。
/// \~english Socket operation results; WAIT_EXPIRED indicates a receive wait timeout.
/// \~
enum class SOCKET_IO_STATUS_T : uint8_t {
    SUCCESS,
    NO_PACKET,
    INTERRUPTED,
    TRANSIENT_FAILURE,
    OPERATION_FAILURE,
    FATAL_FAILURE,
    WAIT_EXPIRED
};

/// \~japanese ログに残す処理の種類。利用者向けのエラー分類とは別に管理する。
/// \~english Type of operation written to the log, separate from user-facing error categories.
/// \~
enum class SOCKET_OPERATION_T : uint8_t { NONE, OPEN, WAIT, RECEIVE, SEND, CLOSE };

/// \~japanese 使うIPv4アドレス。OSから得たバイトの並びのまま比較する。
/// \~english IPv4 address shared by Windows and Linux, compared in the byte order received from the OS.
/// \~
struct IPV4_ADDRESS_T {
    /// \~japanese ネットワークバイト順の32bitアドレス。
    /// \~english 32-bit address in network byte order.
    /// \~
    uint32_t m_networkValue;
};

/// \~japanese ソケットを1回操作した結果。失敗時のサイズは0。OS以外で検出した失敗のエラー番号も0。
/// \~english Result of one socket operation; size is zero on failure, and the error code is zero for failures detected outside the OS.
/// \~
struct SOCKET_IO_RESULT_T {
    /// \~japanese 操作結果の分類。
    /// \~english Operation result classification.
    /// \~
    SOCKET_IO_STATUS_T m_status;
    /// \~japanese 成功した送受信のbyte数。0byte受信も成功となる。
    /// \~english Successfully sent or received bytes; zero-byte reception is successful.
    /// \~
    uint32_t m_size;
    /// \~japanese 失敗直後に取得したOSエラー番号。
    /// \~english OS error number captured immediately after failure.
    /// \~
    int32_t m_nativeError;
};

/// \~japanese
/// \brief 設定が有効なら、処理の種類・結果・OSエラー番号をJSON形式で標準エラー出力（stderr）へ書く。
/// \param c_operation 処理の種類。
/// \param c_nativeError OSエラー番号。番号がない場合は0。
/// \param c_status 操作の結果。
/// \~english
/// \brief When enabled, write the operation, result, and OS error code as JSON to standard error (stderr); let no exception escape.
/// \param c_operation Type of operation.
/// \param c_nativeError OS error code, or zero if none exists.
/// \param c_status Operation result.
/// \~
void LogSocketError(const SOCKET_OPERATION_T c_operation,
                    const int32_t c_nativeError,
                    const SOCKET_IO_STATUS_T c_status) noexcept;

} // namespace Internal
} // namespace UamUdpLib

#endif // UAM_UDP_LIBRARY_SRC_INTERNAL_TRANSPORT_UDP_TYPES_H
