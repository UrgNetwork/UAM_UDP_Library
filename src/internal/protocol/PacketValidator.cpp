#include "internal/protocol/PacketValidator.h"
#include "internal/protocol/PacketReader.h"

namespace UamUdpLib
{
namespace Internal
{
namespace
{

/// \~japanese
/// \brief 確認済みのコマンドと分割番号から固定フレーム長を返す。
/// \param c_commandNumber 共通ヘッダで確認済みの0〜2。
/// \param c_fragment 共通ヘッダで確認済みの1〜Total。
/// \return STXとETXを含む総byte数。
/// \~english
/// \brief Return the fixed frame length for a validated command and fragment number.
/// \param c_commandNumber Command zero through two validated in the common header.
/// \param c_fragment Fragment one through Total validated in the common header.
/// \return Total byte count including STX and ETX.
/// \~
std::size_t GetExpectedPacketSize(const uint8_t c_commandNumber, const uint8_t c_fragment) noexcept
{
    if (c_fragment == 1U) {
        return 47U;
    }
    if (c_commandNumber == 0U && c_fragment == 3U) {
        return 784U;
    }
    if (c_commandNumber == 1U && c_fragment == 5U) {
        return 146U;
    }
    if (c_commandNumber == 2U && c_fragment == 5U) {
        return 144U;
    }
    return 1422U;
}

} // namespace

PARSE_RESULT_T PacketValidator::ValidatePacket(const uint8_t *cp_packet,
                                               const std::size_t c_packetSize) noexcept
{
    if (cp_packet == nullptr) {
        return PARSE_RESULT_T::INVALID_ARGUMENT;
    }
    // \~japanese 最短の受理応答より短い入力は、固定位置を読む前に拒否する。
    // \~english Reject input shorter than the smallest acknowledgment before reading fixed offsets.
    if (c_packetSize < 16U) {
        return PARSE_RESULT_T::FORMAT_ERROR;
    }
    if (cp_packet[0U] != 0x02U || cp_packet[c_packetSize - 1U] != 0x03U) {
        return PARSE_RESULT_T::FORMAT_ERROR;
    }
    uint16_t decodedLength = 0U;
    if (!PacketReader::ReadHex(cp_packet, c_packetSize, 1U, 4U, decodedLength)) {
        return PARSE_RESULT_T::FORMAT_ERROR;
    }
    if (static_cast<std::size_t>(decodedLength) != c_packetSize) {
        return PARSE_RESULT_T::FORMAT_ERROR;
    }
    if (cp_packet[5U] != 0x55U || cp_packet[6U] != 0x52U) {
        return PARSE_RESULT_T::FORMAT_ERROR;
    }
    uint8_t commandNumber = 0U;
    if (!PacketReader::GetCommandNumber(cp_packet, c_packetSize, commandNumber)) {
        return PARSE_RESULT_T::INVALID_COMMAND;
    }
    uint16_t decodedStatus = 0U;
    uint16_t receivedCrc = 0U;
    if (!PacketReader::ReadHex(cp_packet, c_packetSize, 9U, 2U, decodedStatus) ||
        !PacketReader::ReadHex(cp_packet, c_packetSize, c_packetSize - 5U, 4U, receivedCrc)) {
        return PARSE_RESULT_T::FORMAT_ERROR;
    }
    uint16_t calculatedCrc = 0U;
    // \~japanese 受信したままの範囲[1,N-6]を計算し、ASCIIを再生成しない。
    // \~english Compute the received range [1,N-6] directly without regenerating ASCII.
    if (!CalculateCrc16Kermit(cp_packet + 1U, c_packetSize - 6U, calculatedCrc) ||
        receivedCrc != calculatedCrc) {
        return PARSE_RESULT_T::CRC_ERROR;
    }
    if (c_packetSize == 16U) {
        return PARSE_RESULT_T::SUCCESS;
    }
    if (commandNumber == 3U) {
        return PARSE_RESULT_T::INVALID_COMMAND;
    }
    if (c_packetSize < 20U) {
        return PARSE_RESULT_T::FORMAT_ERROR;
    }
    const uint8_t c_expectedTotal =
        commandNumber == 0U ? static_cast<uint8_t>(3U) : static_cast<uint8_t>(5U);
    if (cp_packet[13U] != c_expectedTotal || cp_packet[14U] == 0U ||
        cp_packet[14U] > c_expectedTotal) {
        return PARSE_RESULT_T::INVALID_FRAGMENT_NUMBER;
    }
    // \~japanese Message ID 0は確認済み仕様で禁止される。全byteが0の判定はバイト順に依存しない。
    // \~english Confirmed specifications prohibit Message ID zero; all-zero bytes are independent of byte order.
    if (cp_packet[11U] == 0U && cp_packet[12U] == 0U) {
        return PARSE_RESULT_T::FORMAT_ERROR;
    }
    // \~japanese 固定長を確認してからContext登録を行い、短い偽分割や過剰な確保を拒否する。
    // \~english Check the fixed length before registering the context, rejecting short fake fragments and excessive allocations.
    if (c_packetSize != GetExpectedPacketSize(commandNumber, cp_packet[14U])) {
        return PARSE_RESULT_T::FORMAT_ERROR;
    }
    return PARSE_RESULT_T::SUCCESS;
}

bool PacketValidator::CalculateCrc16Kermit(const uint8_t *cp_data,
                                           const std::size_t c_size,
                                           uint16_t &crc) noexcept
{
    if (cp_data == nullptr) {
        return false;
    }
    uint32_t accumulator = 0U;
    for (std::size_t index = 0U; index < c_size; ++index) {
        accumulator ^= static_cast<uint32_t>(cp_data[index]);
        for (uint32_t bit = 0U; bit < 8U; ++bit) {
            if ((accumulator & 1U) != 0U) {
                accumulator = (accumulator >> 1U) ^ 0x8408U;
            } else {
                accumulator >>= 1U;
            }
        }
    }
    crc = static_cast<uint16_t>(accumulator);
    return true;
}

} // namespace Internal
} // namespace UamUdpLib
