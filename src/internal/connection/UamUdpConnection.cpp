#include "internal/connection/UamUdpConnection.h"
#include <algorithm>
#include "internal/protocol/PacketValidator.h"
#include "internal/protocol/PacketReader.h"
#include "internal/protocol/parser/StatusParser.h"
#include "internal/protocol/parser/ScanDataParser.h"

namespace UamUdpLib
{
namespace Internal
{

UamUdpConnection::UamUdpConnection(void)
    : m_socket()
    , m_contexts()
    , mc_requests()
    , m_lastReceiveBufferList{}
    , m_latestScan{{}, {}, SCAN_MODE_T::DISTANCE, 0U}
    , m_isReset(false)
{}

UamUdpConnection::~UamUdpConnection(void) noexcept = default;

SOCKET_OPEN_RESULT_T UamUdpConnection::Open(const char *cp_sensorIp, const uint16_t c_port) noexcept
{
    if (cp_sensorIp == nullptr) {
        return SOCKET_OPEN_RESULT_T::OPERATION_FAILURE;
    }
    return m_socket.Open(cp_sensorIp, c_port);
}

bool UamUdpConnection::Close(void) noexcept
{
    if (!m_socket.Close()) {
        return false;
    }
    Reset();
    return true;
}

bool UamUdpConnection::IsOpen(void) const noexcept
{
    return m_socket.IsOpen();
}

void UamUdpConnection::Reset(void) noexcept
{
    m_contexts.Clear();
    m_ringBuffer.Clear();
    m_lastReceiveBufferList.clear();
    m_latestScan.distances.clear();
    m_latestScan.levels.clear();
    m_latestScan.scanMode = SCAN_MODE_T::DISTANCE;
    m_latestScan.messageId = 0U;
    m_isReset = true;
}

SOCKET_IO_RESULT_T UamUdpConnection::SendCommand(const uint8_t c_commandNumber)
{
    if (c_commandNumber > 3U) {
        return {SOCKET_IO_STATUS_T::OPERATION_FAILURE, 0U, 0};
    }
    const UR_REQUEST_T &c_request = mc_requests.GetRequests()[c_commandNumber];
    const SOCKET_IO_RESULT_T c_result =
        m_socket.SendOnce(c_request.data(), static_cast<uint32_t>(c_request.size()));
    return c_result;
}

SOCKET_IO_RESULT_T UamUdpConnection::WaitReadable(const int32_t c_timeoutMs)
{
    return m_socket.WaitReadable(c_timeoutMs);
}

void UamUdpConnection::MeasuringData(const uint8_t c_activeCommand,
                                     CONNECTION_EVENT_T &event,
                                     std::function<void(const CONNECTION_EVENT_T &)> callback)
{
    event = CONNECTION_EVENT_T{};
    event.commandNumber = 255U;

    m_isReset = false;
    m_contexts.Expire(std::chrono::steady_clock::now());
    // \~japanese ソケットはノンブロッキング。
    // \~english The socket is nonblocking.
    IPV4_ADDRESS_T source{};
    SOCKET_IO_RESULT_T c_received;
    uint32_t otherIpPacket = 0U;

    while (true) {
        uint8_t buffer[c_maxDatagramSize];
        c_received = m_socket.ReceiveOnce(buffer, c_maxDatagramSize, &source);
        if (c_received.m_status != SOCKET_IO_STATUS_T::SUCCESS) {
            if (c_received.m_status != SOCKET_IO_STATUS_T::NO_PACKET) {
                event.kind = CONNECTION_EVENT_KIND_T::FAILURE;
                event.error = {c_received.m_nativeError != 0 ? ERROR_CATEGORY_T::OS_API_FAILURE
                                                             : ERROR_CATEGORY_T::SOCKET_FAILURE,
                               0U, false, 0U, c_received.m_nativeError};
                if (c_received.m_status == SOCKET_IO_STATUS_T::FATAL_FAILURE) {
                    m_socket.Close();
                }
                if (callback) {
                    callback(event);
                }
            }
            // \~japanese 受信データなし。
            // \~english No data was received.
            break;
        }
        if (c_received.m_size > 0) {
            if (source.m_networkValue != m_socket.GetSensorAddress().m_networkValue) {
                // \~japanese 受信元が固定宛先と異なる場合は無視する。
                // \~english Ignore when the source differs from the fixed destination.
                ++otherIpPacket;
                if (otherIpPacket >= 10U) {
                    // \~japanese 10回以上異なるIPから受信した場合は終了
                    // \~english Stop after receiving 10 datagrams from IP addresses other than the configured destination.
                    break;
                }
                continue;
            }
            m_ringBuffer.Push(buffer, c_received.m_size);
        } else {
            if (TryExtractPacket()) {
                continue;
            }
            // \~japanese 受信データなし。かつ、RingBufferに未処理のパケットもない場合は終了。
            // \~english Stop when no data was received and no unprocessed packet remains in the ring buffer.
            break;
        }
        if (TryExtractPacket()) {
            continue;
        }
    }

    auto tempList = std::vector<std::vector<uint8_t>>();
    std::swap(m_lastReceiveBufferList, tempList);
    for (auto &receiveBuffer : tempList) {
        // \~japanese バッファに残っている受信パケットを1件ずつ処理する。処理対象があればeventに返す。
        // \~english Process remaining buffered packets one at a time and report applicable results in event.
        ParsePacket(c_activeCommand, event, receiveBuffer);
        if (callback) {
            // \~japanese コールバックを実行。
            // \~english Invoke the callback.
            callback(event);
        }
        if (m_isReset) {
            return;
        }
    }
    return;
}

void UamUdpConnection::ReceiveResponse(const uint8_t c_activeCommand, CONNECTION_EVENT_T &event)
{
    // \~japanese ソケットはノンブロッキング。OSの受信バッファから1件だけ直接受け取る。
    // \~english The socket is nonblocking; receive just one datagram directly from the OS buffer.
    IPV4_ADDRESS_T source{};
    SOCKET_IO_RESULT_T c_received;
    uint32_t otherIpPacket = 0U;

    while (true) {
        uint8_t buffer[c_maxDatagramSize];
        c_received = m_socket.ReceiveOnce(buffer, c_maxDatagramSize, &source);
        if (c_received.m_status != SOCKET_IO_STATUS_T::SUCCESS &&
            c_received.m_status != SOCKET_IO_STATUS_T::NO_PACKET) {
            // \~japanese 受信失敗。受信パケットを処理せずにエラーイベントを返す。
            // \~english Receive failure; return an error event without processing a received packet.
            event.kind = CONNECTION_EVENT_KIND_T::FAILURE;
            event.error = {c_received.m_nativeError != 0 ? ERROR_CATEGORY_T::OS_API_FAILURE
                                                         : ERROR_CATEGORY_T::SOCKET_FAILURE,
                           0U, false, 0U, c_received.m_nativeError};
            return;
        }
        if (c_received.m_size > 0) {
            if (source.m_networkValue != m_socket.GetSensorAddress().m_networkValue) {
                // \~japanese 受信元が固定宛先と異なる場合は無視する。
                // \~english Ignore when the source differs from the fixed destination.
                ++otherIpPacket;
                if (otherIpPacket >= 10U) {
                    // \~japanese 10回以上異なるIPから受信した場合は終了
                    // \~english Stop after receiving 10 datagrams from IP addresses other than the configured destination.
                    break;
                }
                continue;
            }
            m_ringBuffer.Push(buffer, c_received.m_size);
        } else {
            if (TryExtractPacket()) {
                break;
            }
            // \~japanese 受信データなし。かつ、RingBufferに未処理のパケットもない場合は終了。
            // \~english Stop when no data was received and no unprocessed packet remains in the ring buffer.
            return;
        }
        if (TryExtractPacket()) {
            break;
        }
    }
    auto processedEnd = m_lastReceiveBufferList.begin();

    while (processedEnd != m_lastReceiveBufferList.end()) {
        const auto &c_receiveBuffer = *processedEnd;
        ++processedEnd;

        // \~japanese 応答待機中は16バイトの受理応答だけを解析する。
        // \~english Parse only 16-byte acknowledgment packets while waiting for a reply.
        if (c_receiveBuffer.size() != static_cast<std::size_t>(16U)) {
            continue;
        }

        // \~japanese 要求したコマンドと異なる応答は読み飛ばす。
        // \~english Skip replies that do not match the requested command.
        uint8_t commandNumber = 0U;
        if (!PacketReader::GetCommandNumber(c_receiveBuffer.data(), c_receiveBuffer.size(),
                                            commandNumber)) {
            continue;
        }

        if (commandNumber != c_activeCommand) {
            continue;
        }

        // \~japanese 対象の応答は正常・異常にかかわらず、解析後に待機を終了する。
        // \~english Stop searching after parsing the matching reply, whether valid or invalid.
        ParsePacket(c_activeCommand, event, c_receiveBuffer);
        break;
    }

    // \~japanese 処理済みの電文だけを削除し、応答より後ろの電文は保持する。
    // \~english Remove processed packets and retain packets following the reply.
    m_lastReceiveBufferList.erase(m_lastReceiveBufferList.begin(), processedEnd);

    return;
}

const UamUdpLib::SCAN_DATA_T &UamUdpConnection::GetLatestScan(void) const
{
    return m_latestScan;
}

void UamUdpConnection::ParsePacket(const uint8_t c_activeCommand,
                                   CONNECTION_EVENT_T &event,
                                   const std::vector<uint8_t> &lastReceiveBuffer)
{
    const std::size_t c_size = static_cast<std::size_t>(lastReceiveBuffer.size());
    event.packetSize = static_cast<uint32_t>(c_size);
    const uint8_t *c_lastReceiveBuffer = lastReceiveBuffer.data();
    const PARSE_RESULT_T c_validation =
        PacketValidator::ValidatePacket(c_lastReceiveBuffer, c_size);
    static_cast<void>(
        PacketReader::GetCommandNumber(c_lastReceiveBuffer, c_size, event.commandNumber));
    if (c_validation != PARSE_RESULT_T::SUCCESS) {
        SetParseError(c_validation, event, lastReceiveBuffer);
        return;
    }
    uint16_t sensorStatus = 0U;
    static_cast<void>(PacketReader::ReadHex(c_lastReceiveBuffer, c_size, 9U, 2U, sensorStatus));
    event.status = static_cast<uint8_t>(sensorStatus);
    if (event.commandNumber != c_activeCommand) {
        // \~japanese 受信コマンド番号が呼出し側の計測UR番号と異なる場合は無視する。
        // \~english Ignore packets whose command number differs from the caller's measurement UR number.
        event.kind = CONNECTION_EVENT_KIND_T::NONE;
        return;
    }
    if (event.status != 0U) {
        // \~japanese ステータスが0以外の場合は、センサーのステータスエラーとして返す。
        // \~english Report a nonzero status as a sensor status error.
        event.kind = CONNECTION_EVENT_KIND_T::FAILURE;
        event.error.category = ERROR_CATEGORY_T::SENSOR_STATUS_ERROR;
        event.error.status = event.status;
        event.error.hasMessageId =
            PacketReader::GetMessageId(c_lastReceiveBuffer, c_size, event.error.messageId);
        if (event.error.hasMessageId && c_lastReceiveBuffer[14U] != 1U) {
            // \~japanese 受信パケットのMessage IDに対応するContextを破棄する。
            // \~english Discard the context corresponding to the received packet's Message ID.
            m_contexts.Discard(event.error.messageId);
        }
        return;
    }
    if (c_size == 16U) {
        // \~japanese 16byteの応答は、コマンド番号とステータスだけを返す。
        // \~english A 16-byte reply returns only the command number and status.
        event.kind = CONNECTION_EVENT_KIND_T::REPLY;
        return;
    }
    // \~japanese 通信上の番号1は状態、2以降は計測。既存の通信形式を維持する。
    // \~english Wire fragment one carries status and two onward carry measurements; preserve the existing format.
    if (c_lastReceiveBuffer[14U] == 1U) {
        PARSED_STATUS_PACKET_T statusPacket{};
        const PARSE_RESULT_T c_statusResult =
            StatusParser::Parse(c_lastReceiveBuffer, c_size, statusPacket);
        if (c_statusResult != PARSE_RESULT_T::SUCCESS) {
            SetParseError(c_statusResult, event, lastReceiveBuffer);
            return;
        }
        event.sensorData = statusPacket.sensorData;
        event.kind = CONNECTION_EVENT_KIND_T::STATUS;
        return;
    }

    PACKET_LIST_T packets{};
    PARSE_RESULT_T parseResult = PARSE_RESULT_T::SUCCESS;
    // \~japanese 受信パケットをContextManagerに渡し、完成した場合は番号順の生バイト列を返す。
    // \~english Pass the received packet to the context manager, returning ordered raw bytes when the scan completes.
    const CONTEXT_RESULT_T c_added = m_contexts.Add(
        c_lastReceiveBuffer, c_size, std::chrono::steady_clock::now(), packets, parseResult);
    if (c_added == CONTEXT_RESULT_T::INVALID_PACKET) {
        SetParseError(parseResult, event, lastReceiveBuffer);
        return;
    }
    if (c_added == CONTEXT_RESULT_T::DUPLICATE_FRAGMENT) {
        // \~japanese 受信パケットが重複、またはContextManagerのリソース不足。受信パケットを破棄し、エラーイベントを返す。
        // \~english Received packet is a duplicate or the context manager is out of resources; discard the received packet and return an error event.
        event.kind = CONNECTION_EVENT_KIND_T::FAILURE;
        event.error.category = ERROR_CATEGORY_T::DUPLICATE_PACKET;
        event.error.hasMessageId =
            PacketReader::GetMessageId(c_lastReceiveBuffer, c_size, event.error.messageId);
        return;
    }
    event.kind = CONNECTION_EVENT_KIND_T::FRAGMENT;
    if (c_added != CONTEXT_RESULT_T::COMPLETE) {
        return;
    }
    SCAN_DATA_T scan{};
    const PARSE_RESULT_T c_scanResult = ScanDataParser::Parse(packets, scan);
    if (c_scanResult != PARSE_RESULT_T::SUCCESS) {
        SetParseError(c_scanResult, event, lastReceiveBuffer);
        return;
    }
    // \~japanese 所有vectorを交換し、最新正常スキャンだけを残す。生値の単位を変えない。
    // \~english Swap owned vectors to retain only the latest valid scan without changing raw units.
    m_latestScan.distances.swap(scan.distance);
    m_latestScan.levels.swap(scan.level);
    m_latestScan.messageId = scan.messageId;
    m_latestScan.scanMode = static_cast<SCAN_MODE_T>(scan.commandNumber);
    event.kind = CONNECTION_EVENT_KIND_T::SCAN_COMPLETED;
}

void UamUdpConnection::SetParseError(const PARSE_RESULT_T c_result,
                                     CONNECTION_EVENT_T &event,
                                     const std::vector<uint8_t> &lastReceiveBuffer)
{
    event.kind = CONNECTION_EVENT_KIND_T::FAILURE;
    ERROR_CATEGORY_T category = ERROR_CATEGORY_T::HEADER_ERROR;
    switch (c_result) {
    case PARSE_RESULT_T::CRC_ERROR:
        category = ERROR_CATEGORY_T::CRC_ERROR;
        break;
    case PARSE_RESULT_T::INVALID_FRAGMENT_NUMBER:
        category = ERROR_CATEGORY_T::SEQUENCE_ERROR;
        break;
    case PARSE_RESULT_T::INVALID_ARGUMENT:
        category = ERROR_CATEGORY_T::OPERATION_FAILURE;
        break;
    default:
        break;
    }
    event.error.category = category;
    event.error.hasMessageId = PacketReader::GetClaimedMessageId(
        lastReceiveBuffer.data(), lastReceiveBuffer.size(), event.error.messageId);
    if (event.error.hasMessageId) {
        m_contexts.Discard(event.error.messageId);
    }
}

bool UamUdpConnection::TryExtractPacket()
{
    bool ret = false;
    while (true) {
        const uint32_t c_availableSize = m_ringBuffer.GetSize();
        if (c_availableSize == 0U) {
            return ret;
        }

        // \~japanese 最初のSTX候補を探す。探索量は現在の保持バイト数まで。
        // \~english Find the first STX candidate, scanning only currently retained bytes.
        uint32_t stxOffset = 0U;
        uint8_t receivedByte = 0U;

        if (!FindSTX(stxOffset, receivedByte)) {
            return ret;
        }

        if (stxOffset != 0U) {
            // \~japanese STXより前だけを捨てる。
            // \~english Discard bytes before STX.
            m_ringBuffer.Discard(stxOffset);
        }

        uint16_t decodedLength = 0U;
        if (!FindLength(decodedLength)) {
            // \~japanese Lengthが見つからない場合は、STXを含めて保持する。
            // \~english Keep the buffered bytes, including STX, when Length is missing.
            return ret;
        }
        // \~japanese 最初に現れるETXではなく、Lengthが指定する最終バイトを確認する。
        // \~english Check the final byte specified by Length, not the first occurrence of ETX.
        uint8_t endByte = 0U;
        if (!m_ringBuffer.Peek(static_cast<uint32_t>(decodedLength) - 1U, &endByte, 1U)) {
            return ret;
        }

        if (endByte != 0x03U) {
            // \~japanese ETXが見つからない場合は、STXを含めて保持する。
            // \~english Keep the buffered bytes, including STX, when ETX is missing.
            m_ringBuffer.Discard(1U);
            continue;
        }
        std::vector<uint8_t> c_outputBuffer(decodedLength);

        if (!m_ringBuffer.Pop(c_outputBuffer.data(), static_cast<uint32_t>(decodedLength))) {
            return ret;
        }
        m_lastReceiveBufferList.push_back(std::move(c_outputBuffer));
        ret = true;
    }
}

bool UamUdpConnection::FindSTX(uint32_t &stxOffset, uint8_t &receivedByte)
{
    const uint32_t c_availableSize = m_ringBuffer.GetSize();
    stxOffset = 0U;
    receivedByte = 0U;

    while (stxOffset < c_availableSize) {
        if (!m_ringBuffer.Peek(stxOffset, &receivedByte, 1U)) {
            return false;
        }
        if (receivedByte == 0x02U) {
            return true;
        }
        ++stxOffset;
    }
    if (stxOffset == c_availableSize) {
        // \~japanese STXが見つからなかった場合は、保持分をすべて破棄する。
        // \~english Discard all retained bytes when STX is not found.
        m_ringBuffer.Clear();
    }
    return false;
}

bool UamUdpConnection::FindLength(uint16_t &length)
{
    const uint32_t c_availableSize = m_ringBuffer.GetSize();
    const uint32_t c_prefixSize = 5U;
    if (c_availableSize < c_prefixSize) {
        return false;
    }

    // \~japanese STXと4文字のLengthだけを読む。
    // \~english Read only STX and the four Length characters.
    std::array<uint8_t, 5U> prefix{};
    if (!m_ringBuffer.Peek(0U, prefix.data(), c_prefixSize)) {
        return false;
    }

    uint16_t decodedLength = 0U;
    if (!PacketReader::ReadHex(prefix.data(), prefix.size(), static_cast<std::size_t>(1U),
                               static_cast<std::size_t>(4U), decodedLength)) {
        m_ringBuffer.Discard(1U);
        return false;
    }

    const uint16_t c_minFrameSize = 16U;
    const uint16_t c_maxFrameSize = 1422U;

    if (decodedLength < c_minFrameSize || decodedLength > c_maxFrameSize) {
        m_ringBuffer.Discard(1U);
        return false;
    }

    if (c_availableSize < decodedLength) {
        // \~japanese 本文中のSTXやETXでは分割せず、Length分がそろうまで保持する。
        // \~english Keep buffering until the declared number of bytes arrives, treating STX and ETX inside the body as data.
        return false;
    }
    length = static_cast<uint32_t>(decodedLength);
    return true;
}

} // namespace Internal
} // namespace UamUdpLib
