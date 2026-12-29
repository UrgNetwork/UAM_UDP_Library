#ifndef UAM_UDP_LIBRARY_SRC_INTERNAL_PLATFORM_SOCKET_PLATFORM_H // UAM_UDP_LIBRARY_SRC_INTERNAL_PLATFORM_SOCKET_PLATFORM_H
#define UAM_UDP_LIBRARY_SRC_INTERNAL_PLATFORM_SOCKET_PLATFORM_H

#include "internal/transport/UdpTypes.h"

#if defined(_WIN32) // _WIN32
#include <winsock2.h>
#endif // _WIN32

namespace UamUdpLib
{
namespace Internal
{

/// \~japanese
/// \brief OSエラー番号から操作の結果を決める。未知の待機・受信エラーは通信を止め、未知の送信エラーはその送信だけ失敗とする。
/// \param c_operation エラーが発生した操作。
/// \param c_nativeError 直後に取得したOS番号。
/// \return 操作の結果。
/// \~english
/// \brief Decide the result from an OS error code; unknown wait/receive errors stop communication, while unknown send errors fail only that send.
/// \param c_operation Operation that failed.
/// \param c_nativeError OS code captured immediately after failure.
/// \return Operation result.
/// \~
SOCKET_IO_STATUS_T ClassifySocketError(const SOCKET_OPERATION_T c_operation,
                                       const int32_t c_nativeError) noexcept;

/// \~japanese Windows/Linuxの通信APIを呼び分け、固定宛先のUDPソケットを管理する。破棄時にはソケットを閉じ、成功したWSAStartupの分だけWSACleanupも呼ぶ。
/// \~english Call the Windows/Linux networking APIs and manage a UDP socket with a fixed destination. On destruction, close the socket and match each successful WSAStartup with WSACleanup.
/// \~
class SocketPlatform final
{
public:
    /// \~japanese \brief 無効なハンドルと空の宛先で初期化する。
    /// \~english \brief Initialize with an invalid handle and empty destination.
    /// \~
    SocketPlatform(void) noexcept;
    /// \~japanese \brief 送受信が終わってから、ソケットなどの通信資源を解放する。
    /// \~english \brief Release the socket and other networking resources after sending and receiving end.
    /// \~
    ~SocketPlatform(void) noexcept;
    /// \~japanese \brief 同じソケットを2回閉じないよう、コピーを禁止する。
    /// \~english \brief Disable copying to prevent closing the same socket twice.
    /// \~
    SocketPlatform(const SocketPlatform &c_other) = delete;
    /// \~japanese \brief 所有資源のコピー代入を禁止する。
    /// \~english \brief Prohibit copy assignment of owned resources.
    /// \~
    SocketPlatform &operator=(const SocketPlatform &c_other) = delete;

    /// \~japanese \brief INADDR_ANYで受信ポートを確保し、データの到着を待たずに受信できる設定にする。
    /// \param cp_sensorIp センサのIPv4文字列。NULL不可。
    /// \param c_localPort 1024〜65535のローカルポート。既定10940。
    /// \return 成功時はSUCCESS。IPv4の変換失敗または許可範囲外はINVALID_ARGUMENT。他の失敗はOPERATION_FAILURE。
    /// \~english \brief Bind the receive port on INADDR_ANY and set receives to return without waiting for data.
    /// \param cp_sensorIp Sensor IPv4 text; NULL is not allowed.
    /// \param c_localPort Local port from 1024 through 65535; default is 10940.
    /// \return SUCCESS on success, INVALID_ARGUMENT for IPv4 conversion or range failures, and OPERATION_FAILURE for other failures.
    /// \~
    SOCKET_OPEN_RESULT_T Open(const char *cp_sensorIp,
                              const uint16_t c_localPort = c_sensorPort) noexcept;
    /// \~japanese
    /// \brief selectを1回呼び、指定時間まで受信を待つ。
    /// \param c_timeoutMs 待機時間（ミリ秒）。負値はselectへnullptrを渡して無期限に待つ。0は無効。
    /// \return 満了時WAIT_EXPIRED。ソケット失敗は別の結果を返す。
    /// \~english
    /// \brief Call select once to wait for data up to the specified time.
    /// \param c_timeoutMs Wait time in milliseconds; negative passes nullptr to select for an indefinite wait. Zero is invalid.
    /// \return WAIT_EXPIRED on expiration; socket failures return a different result.
    /// \~
    SOCKET_IO_RESULT_T WaitReadable(int32_t c_timeoutMs);
    /// \~japanese \brief recvfromを1回呼び、受信データと送信元IPを取得する。
    /// \param p_data 呼出し側が用意する領域。NULL不可。
    /// \param c_capacity 65507byte以上の領域容量。
    /// \param p_source NULL不可、成功時のみ更新するIPv4出力。
    /// \return 受信の結果。失敗時サイズは0。
    /// \~english \brief Call recvfrom once to obtain received data and the sender IP.
    /// \param p_data Caller-provided storage; NULL is not allowed.
    /// \param c_capacity Storage capacity of at least 65507 bytes.
    /// \param p_source Non-null IPv4 output updated only on success.
    /// \return Receive result with zero size on failure.
    /// \~
    SOCKET_IO_RESULT_T
    ReceiveOnce(uint8_t *p_data, const uint32_t c_capacity, IPV4_ADDRESS_T *p_source) noexcept;
    /// \~japanese \brief sendtoを1回呼び、保存済みのセンサIPへ送る。
    /// \param cp_data 呼出し側が用意したデータ。NULL不可。
    /// \param c_size 0〜65507のbyte数。
    /// \return 送信の結果。失敗時サイズは0。
    /// \~english \brief Call sendto once to send data to the saved sensor IP.
    /// \param cp_data Caller-provided data; NULL is not allowed.
    /// \param c_size Byte count from 0 through 65507.
    /// \return Send result with zero size on failure.
    /// \~
    SOCKET_IO_RESULT_T SendOnce(const uint8_t *cp_data, const uint32_t c_size);
    /// \~japanese \brief ソケットを閉じる。closeが割り込まれても呼び直さない。
    /// \~english \brief Close the socket; do not call close again if it is interrupted.
    /// \~
    bool Close(void) noexcept;
    /// \~japanese \brief 所有するハンドルが有効かを返す。
    /// \return 有効ならtrue。
    /// \~english \brief Report whether the owned handle is valid.
    /// \return True if valid.
    /// \~
    bool IsOpen(void) const noexcept;
    /// \~japanese \brief 保存した宛先IPv4を返す。
    /// \return ネットワークバイト順のIPv4。閉じている場合は0。
    /// \~english \brief Return the saved destination IPv4.
    /// \return IPv4 in network byte order, or zero while closed.
    /// \~
    IPV4_ADDRESS_T GetSensorAddress(void) const noexcept;

private:
    /// \~japanese \brief 実ソケットを開く。
    /// \~english \brief Open the OS socket.
    /// \~
    /// \copydetails Open
    SOCKET_OPEN_RESULT_T OpenNative(const char *cp_sensorIp,
                                    const uint16_t c_localPort) noexcept;
    /// \~japanese \brief 実ソケットの受信を待つ。
    /// \~english \brief Wait for the OS socket to become readable.
    /// \~
    /// \copydetails WaitReadable
    SOCKET_IO_RESULT_T WaitReadableNative(const int32_t c_timeoutMs);
    /// \~japanese \brief 実ソケットで1回受信する。
    /// \~english \brief Receive once on the OS socket.
    /// \~
    /// \copydetails ReceiveOnce
    SOCKET_IO_RESULT_T ReceiveOnceNative(uint8_t *p_data,
                                         const uint32_t c_capacity,
                                         IPV4_ADDRESS_T *p_source) noexcept;
    /// \~japanese \brief 実ソケットで1回送信する。
    /// \~english \brief Send once on the OS socket.
    /// \~
    /// \copydetails SendOnce
    SOCKET_IO_RESULT_T SendOnceNative(const uint8_t *cp_data, const uint32_t c_size);
    /// \~japanese \brief 通信資源を解放する。
    /// \~english \brief Release OS networking resources.
    /// \~
    /// \copydetails Close
    bool CloseNative(void) noexcept;
    /// \~japanese \brief OSハンドルの有効性を調べる。
    /// \~english \brief Check the OS handle.
    /// \~
    /// \copydetails IsOpen
    bool IsNativeOpen(void) const noexcept;
    /// \~japanese \brief 実ソケットの宛先を返す。
    /// \~english \brief Return the OS socket destination.
    /// \~
    /// \copydetails GetSensorAddress
    IPV4_ADDRESS_T GetNativeSensorAddress(void) const noexcept;
    /// \~japanese
    /// \brief Open中のOSエラーを分類し、必要なら記録してから取得済みの通信資源を解放する。
    /// \param cp_api 失敗したAPI名。呼出し中は有効であること。NULLならunknownと記録する。
    /// \return OPERATION_FAILURE。OSエラー番号は資源を解放する前に取得する。
    /// \~english
    /// \brief Classify an OS error during Open, log it if needed, and release any acquired networking resources.
    /// \param cp_api Failed API name, valid during the call; NULL is recorded as unknown.
    /// \return OPERATION_FAILURE. Capture the OS error code before releasing resources.
    /// \~
    SOCKET_OPEN_RESULT_T HandleOpenFailure(const char *cp_api) noexcept;
    /// \~japanese OSが返したソケットの識別値。WindowsではSOCKETを直接保持し、API呼出しごとの型変換を省く。
    /// \~english Socket identifier returned by the OS; retain SOCKET directly on Windows to avoid a conversion at each API call.
    /// \~
#if defined(_WIN32)
    SOCKET m_handle;
#else  // _WIN32
    int32_t m_handle;
#endif // _WIN32
#if defined(_WIN32)
    /// \~japanese WSAStartupに成功し、後でWSACleanupを呼ぶ必要があればtrue。
    /// \~english True if WSAStartup succeeded and WSACleanup must be called later.
    /// \~
    bool m_hasStartup;
#endif // _WIN32
    /// \~japanese Open成功後に固定する送信先。
    /// \~english Destination fixed after successful Open.
    /// \~
    IPV4_ADDRESS_T m_sensorAddress;
};

} // namespace Internal
} // namespace UamUdpLib

#endif // UAM_UDP_LIBRARY_SRC_INTERNAL_PLATFORM_SOCKET_PLATFORM_H
