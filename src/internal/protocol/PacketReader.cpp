#include "internal/protocol/PacketReader.h"

namespace UamUdpLib
{
namespace Internal
{

bool PacketReader::ReadHex(const uint8_t *cp_data,
                           const std::size_t c_size,
                           const std::size_t c_offset,
                           const std::size_t c_digitCount,
                           uint16_t &value) noexcept
{
    if (cp_data == nullptr || c_digitCount == 0U || c_digitCount > 4U || c_offset > c_size ||
        c_digitCount > c_size - c_offset) {
        // \~japanese 0桁や5桁以上の16進数は、16bitの範囲外であり、固定位置の読み取りに失敗する。
        // \~english Zero or more than four hex digits are out of the 16-bit
        return false;
    }
    uint32_t decoded = 0U;
    for (std::size_t index = 0U; index < c_digitCount; ++index) {
        const uint32_t c_character = static_cast<uint32_t>(cp_data[c_offset + index]);
        uint32_t digit = 0U;
        if (c_character >= 0x30U && c_character <= 0x39U) {
            digit = c_character - 0x30U;
        } else if (c_character >= 0x41U && c_character <= 0x46U) {
            digit = c_character - 0x41U + 10U;
        } else if (c_character >= 0x61U && c_character <= 0x66U) {
            digit = c_character - 0x61U + 10U;
        } else {
            return false;
        }
        decoded = (decoded << 4U) | digit;
    }
    value = static_cast<uint16_t>(decoded);
    return true;
}

bool PacketReader::Read16(const uint8_t *cp_data,
                          const std::size_t c_size,
                          const std::size_t c_offset,
                          uint16_t &value) noexcept
{
    if (cp_data == nullptr || c_offset > c_size || 2U > c_size - c_offset) {
        return false;
    }
    const uint32_t c_first = static_cast<uint32_t>(cp_data[c_offset]);
    const uint32_t c_second = static_cast<uint32_t>(cp_data[c_offset + 1U]);
    // \~japanese 上位byteから組み立て、PCのメモリ上のバイト順に依存せずURの生値を読む。
    // \~english Assemble the high byte first to read raw UR values independently of the PC memory byte order.
    value = static_cast<uint16_t>((c_first << 8U) | c_second);
    return true;
}

bool PacketReader::Read32(const uint8_t *cp_data,
                          const std::size_t c_size,
                          const std::size_t c_offset,
                          uint32_t &value) noexcept
{
    if (cp_data == nullptr || c_offset > c_size || 4U > c_size - c_offset) {
        return false;
    }
    uint32_t decoded = 0U;
    // \~japanese URのビッグエンディアンに従い、上位byteから順に復元する。
    // \~english Decode bytes from high to low as required by the UR big-endian format.
    for (std::size_t index = 0U; index < 4U; ++index) {
        decoded = (decoded << 8U) | static_cast<uint32_t>(cp_data[c_offset + index]);
    }
    value = decoded;
    return true;
}

bool PacketReader::GetCommandNumber(const uint8_t *cp_packet,
                                    const std::size_t c_packetSize,
                                    uint8_t &commandNumber) noexcept
{
    if (cp_packet == nullptr || c_packetSize < 9U) {
        return false;
    }
    if (cp_packet[5U] != 0x55U || cp_packet[6U] != 0x52U || cp_packet[7U] != 0x30U ||
        cp_packet[8U] < 0x30U || cp_packet[8U] > 0x33U) {
        return false;
    }
    commandNumber = static_cast<uint8_t>(static_cast<uint32_t>(cp_packet[8U]) - 0x30U);
    return true;
}

bool PacketReader::GetMessageId(const uint8_t *cp_packet,
                                const std::size_t c_packetSize,
                                uint16_t &messageId) noexcept
{
    if (cp_packet == nullptr || c_packetSize < 20U) {
        return false;
    }
    if (cp_packet[0U] != 0x02U || cp_packet[c_packetSize - 1U] != 0x03U) {
        return false;
    }
    uint16_t decodedLength = 0U;
    uint8_t commandNumber = 0U;
    if (!ReadHex(cp_packet, c_packetSize, 1U, 4U, decodedLength) ||
        static_cast<std::size_t>(decodedLength) != c_packetSize ||
        !GetCommandNumber(cp_packet, c_packetSize, commandNumber) || commandNumber > 2U) {
        return false;
    }
    const uint8_t c_expectedTotal =
        commandNumber == 0U ? static_cast<uint8_t>(3U) : static_cast<uint8_t>(5U);
    if (cp_packet[13U] != c_expectedTotal || cp_packet[14U] == 0U ||
        cp_packet[14U] > c_expectedTotal) {
        return false;
    }
    uint16_t decodedId = 0U;
    if (!Read16(cp_packet, c_packetSize, 11U, decodedId)) {
        return false;
    }
    if (decodedId == 0U) {
        return false;
    }
    messageId = decodedId;
    return true;
}

bool PacketReader::GetClaimedMessageId(const uint8_t *cp_packet,
                                       const std::size_t c_packetSize,
                                       uint16_t &messageId) noexcept
{
    // \~japanese 固定ヘッダと末尾のCRC/ETXが重ならない長さを先に確認する。
    // \~english Check that the fixed header and trailing CRC/ETX do not overlap before reading offsets.
    if (cp_packet == nullptr || c_packetSize < 22U) {
        return false;
    }
    if (cp_packet[0U] != 0x02U || cp_packet[c_packetSize - 1U] != 0x03U) {
        return false;
    }
    uint16_t length = 0U;
    uint8_t command = 0U;
    uint16_t decodedId = 0U;
    if (!ReadHex(cp_packet, c_packetSize, 1U, 4U, length) ||
        static_cast<std::size_t>(length) != c_packetSize ||
        !GetCommandNumber(cp_packet, c_packetSize, command) || command > 2U ||
        !Read16(cp_packet, c_packetSize, 11U, decodedId) || decodedId == 0U) {
        return false;
    }
    messageId = decodedId;
    return true;
}

} // namespace Internal
} // namespace UamUdpLib
