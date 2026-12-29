#ifndef UAM_UDP_LIBRARY_INTERNAL_UAM_UDP_CONNECTION_H // UAM_UDP_LIBRARY_INTERNAL_UAM_UDP_CONNECTION_H
#define UAM_UDP_LIBRARY_INTERNAL_UAM_UDP_CONNECTION_H

#include "Uam/UamDriver.h"
#include "internal/platform/SocketPlatform.h"
#include "internal/protocol/RequestBuilder.h"
#include "internal/protocol/ScanContextManager.h"
#include "internal/connection/ReceiveRingBuffer.h"
#include <array>

namespace UamUdpLib
{
namespace Internal
{

/// \~japanese 1回の処理結果。
/// \~english Result of one processing call. \~
enum class CONNECTION_EVENT_KIND_T : uint8_t {
    NONE,     // \~japanese 受信なし、または対象外。 \~english No input or out-of-scope input. \~
    REPLY,    // \~japanese 受理応答。 \~english Acknowledgment. \~
    FRAGMENT, // \~japanese 計測分割。 \~english Measurement fragment. \~
    STATUS,   // \~japanese 状態分割。 \~english Status fragment. \~
    SCAN_COMPLETED, // \~japanese 完成スキャン。 \~english Completed scan. \~
    FAILURE         // \~japanese 受信エラー。 \~english Reception failure. \~
};

/// \~japanese 受信1件の解析値。完成スキャンは接続側が所有し、GetLatestScanで参照する。
/// \~english Parsed values for one reception; the connection owns completed scans exposed by GetLatestScan. \~
struct CONNECTION_EVENT_T {
    CONNECTION_EVENT_KIND_T kind;
    uint32_t packetSize;
    uint8_t commandNumber;
    uint8_t status;
    OPERATION_STATUS_PARAMS_T sensorData;
    ERROR_EVENT_T error;
};

/// \~japanese ソケット・分割管理・保持済み要求を直接所有する。
/// \~english Owns the socket, fragment manager, and stored requests directly. \~
class UamUdpConnection final
{
public:
    /// \~japanese \brief 空の接続と固定受信領域を初期化する。
    /// \~english \brief Initialize an empty connection and fixed receive storage. \~
    UamUdpConnection(void);
    /// \~japanese \brief 所有するソケットと解析領域を解放する。
    /// \~english \brief Release the owned socket and parsing storage. \~
    ~UamUdpConnection(void) noexcept;
    /// \~japanese
    /// \brief 固定宛先でソケットを開く。
    /// \param cp_sensorIp NULL不可の宛先IPv4文字列。
    /// \param c_port ローカルポート。
    /// \return ソケットの結果。NULLの場合はOPERATION_FAILURE。
    /// \~english
    /// \brief Open a socket with a fixed destination.
    /// \param cp_sensorIp Non-null destination IPv4 text.
    /// \param c_port Local port.
    /// \return The socket open result, or OPERATION_FAILURE if the pointer is NULL.
    /// \~
    SOCKET_OPEN_RESULT_T Open(const char *cp_sensorIp, uint16_t c_port) noexcept;
    /// \~japanese \brief 応答待ちをせず閉じ、全解析データを消す。
    /// \~english \brief Close without waiting for replies and clear all parsed data. \~
    bool Close(void) noexcept;
    /// \~japanese \brief 有効なソケットを所有していればtrueを返す。
    /// \~english \brief Return true when a valid socket is owned. \~
    bool IsOpen(void) const noexcept;
    /// \~japanese \brief 全Contextと最新スキャンを消す。
    /// \~english \brief Clear all contexts and the latest scan. \~
    void Reset(void) noexcept;
    /// \~japanese \brief 保持済み要求を1回送る。 \param c_commandNumber UR番号0～3。 \return OS番号を含む送信結果。
    /// \~english \brief Send a retained request once. \param c_commandNumber UR number zero through three. \return Send result including OS code. \~
    SOCKET_IO_RESULT_T SendCommand(uint8_t c_commandNumber);
    /// \~japanese \brief 同期コマンド用に待機する。 \param c_timeoutMs 待機ms。負値は無期限。0は無効。 \return 待機結果。
    /// \~english \brief Wait for a synchronous command. \param c_timeoutMs Wait in ms; negative waits indefinitely. Zero is invalid. \return Wait result. \~
    SOCKET_IO_RESULT_T WaitReadable(int32_t c_timeoutMs);
    /// \~japanese \brief 最大1受信または1期限切れを処理する。 \param c_activeCommand 計測UR番号。
    /// \param event 毎回初期化する出力。参照は保持しない。
    /// \param callback 処理結果を受け取る任意のコールバック。
    /// \~english \brief Process at most one reception or expiration. \param c_activeCommand Measurement UR number.
    /// \param event Output initialized on every call. The reference is not retained.
    /// \param callback Optional callback that receives processing results. \~
    void MeasuringData(uint8_t c_activeCommand,
                       CONNECTION_EVENT_T &event,
                       std::function<void(const CONNECTION_EVENT_T &)> callback = nullptr);
    /// \~japanese \brief 最新の完成スキャンを返す。参照は次の処理・Reset・Closeまで有効。
    /// \~english \brief Return the latest completed scan; valid until the next processing call, Reset, or Close. \~
    const UamUdpLib::SCAN_DATA_T &GetLatestScan(void) const;

    /// \~japanese
    /// \brief 初回応答の受信を確認する。
    /// \param c_activeCommand 計測UR番号。
    /// \param event 解析出力。
    /// \~english
    /// \brief Check for the first reply.
    /// \param c_activeCommand Measurement UR number.
    /// \param event Parsed output.
    /// \~
    void ReceiveResponse(const uint8_t c_activeCommand, CONNECTION_EVENT_T &event);

private:
    /// \~japanese \brief 受信バイト列を解析し、eventに結果を返す。
    /// \param c_activeCommand 計測UR番号。 \param event 解析出力。
    /// \param lastReceiveBufferList 解析する受信バイト列。
    /// \~english \brief Parse the received bytes and write the result to event.
    /// \param c_activeCommand Measurement UR number. \param event Parsed output.
    /// \param lastReceiveBufferList Received bytes to parse. \~
    void ParsePacket(uint8_t c_activeCommand,
                     CONNECTION_EVENT_T &event,
                     const std::vector<uint8_t> &lastReceiveBufferList);
    /// \~japanese \brief 共通解析エラーを変換し、読み取れたIDの未完成データを捨てる。
    /// \param c_result 解析結果。 \param event エラー出力。
    /// \param lastReceiveBuffer Message IDを読み取る受信バイト列。
    /// \~english \brief Convert a parse failure and discard incomplete data for a readable ID.
    /// \param c_result Parse result. \param event Error output.
    /// \param lastReceiveBuffer Received bytes from which to read the Message ID. \~
    void SetParseError(PARSE_RESULT_T c_result,
                       CONNECTION_EVENT_T &event,
                       const std::vector<uint8_t> &lastReceiveBuffer);

    /// \~japanese \brief リングバッファに読み込み可能な電文があることを確認する。
    /// \return 電文を取り出した場合はtrue。
    /// \~english \brief Check for a readable packet in the ring buffer.
    /// \return True if a packet was extracted. \~
    bool TryExtractPacket(void);

    /// \~japanese
    /// \brief リングバッファにSTXがあることを確認する。
    /// \param stxOffset STXのオフセット。
    /// \param receivedByte 最後に読み取ったバイト。
    /// \return STXが見つかった場合はtrue。
    /// \~english
    /// \brief Check for STX in the ring buffer.
    /// \param stxOffset Offset of STX.
    /// \param receivedByte Last byte read.
    /// \return True if STX was found.
    /// \~
    bool FindSTX(uint32_t &stxOffset, uint8_t &receivedByte);

    /// \~japanese
    /// \brief リングバッファにLengthがあることを確認する。
    /// \param length 受信バイト数。
    /// \return 有効なLengthを読み取り、その長さの電文がそろった場合はtrue。
    /// \~english
    /// \brief Check for Length in the ring buffer.
    /// \param length Received byte count.
    /// \return True if Length is valid and the full packet is available.
    /// \~
    bool FindLength(uint16_t &length);

    SocketPlatform m_socket;
    ScanContextManager m_contexts;
    const RequestBuilder mc_requests;
    std::vector<std::vector<uint8_t>> m_lastReceiveBufferList;
    UamUdpLib::SCAN_DATA_T m_latestScan;
    ReceiveRingBuffer m_ringBuffer;
    bool m_isReset;
};
} // namespace Internal
} // namespace UamUdpLib
#endif // UAM_UDP_LIBRARY_INTERNAL_UAM_UDP_CONNECTION_H
