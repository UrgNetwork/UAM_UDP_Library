#include "internal/protocol/parser/StatusParser.h"
#include "internal/protocol/PacketValidator.h"
#include "internal/protocol/PacketReader.h"

namespace UamUdpLib
{
namespace Internal
{

PARSE_RESULT_T StatusParser::Parse(const uint8_t *cp_packet,
                                   const std::size_t c_packetSize,
                                   PARSED_STATUS_PACKET_T &result) noexcept
{
    if (cp_packet == nullptr) {
        return PARSE_RESULT_T::INVALID_ARGUMENT;
    }
    if (cp_packet[14U] != 1U) {
        return PARSE_RESULT_T::INVALID_FRAGMENT_NUMBER;
    }
    // \~japanese 一時領域へ全項目を復元し、失敗時に呼出し側の前回値を保つ。
    // \~english Decode every field into temporary storage to preserve the caller's previous value on failure.
    PARSED_STATUS_PACKET_T parsed{};
    uint16_t decodedStatus = 0U;
    if (!PacketReader::GetMessageId(cp_packet, c_packetSize, parsed.messageId) ||
        !PacketReader::ReadHex(cp_packet, c_packetSize, 1U, 4U, parsed.length) ||
        !PacketReader::ReadHex(cp_packet, c_packetSize, 9U, 2U, decodedStatus) ||
        !PacketReader::Read16(cp_packet, c_packetSize, 31U, parsed.sensorData.encoderVelocity) ||
        !PacketReader::Read32(cp_packet, c_packetSize, 33U, parsed.sensorData.timestamp) ||
        !PacketReader::Read16(cp_packet, c_packetSize, 40U,
                              parsed.sensorData.encoderAngleVelocity) ||
        !PacketReader::ReadHex(cp_packet, c_packetSize, 42U, 4U, parsed.crc)) {
        return PARSE_RESULT_T::FORMAT_ERROR;
    }
    parsed.stx = cp_packet[0U];
    parsed.commandHeader = {{cp_packet[5U], cp_packet[6U]}};
    parsed.commandSubHeader = {{cp_packet[7U], cp_packet[8U]}};
    parsed.status = static_cast<uint8_t>(decodedStatus);
    parsed.totalFragments = cp_packet[13U];
    parsed.currentFragmentNumber = cp_packet[14U];
    parsed.sensorData.operatingMode = cp_packet[15U];
    // \~japanese 16ビットの領域へ保存し、生値255に1を加えた256も保持する。
    // \~english Store in a 16-bit field to retain 256 after adding one to the raw value 255.
    parsed.sensorData.areaNumber =
        static_cast<uint16_t>(static_cast<uint32_t>(cp_packet[16U]) + 1U);
    parsed.sensorData.errorStatus = cp_packet[17U];
    parsed.sensorData.lastErrorNumber = static_cast<uint16_t>(
        static_cast<uint32_t>(cp_packet[18U]) +
        0x40U); // \~japanese エラーステータス値7セグ表示用の0x40加算を行う。 \~english Add 0x40 to the raw error value for the seven-segment display. \~
    parsed.sensorData.lockoutStatus = cp_packet[19U];
    parsed.sensorData.ossd1Status = cp_packet[20U];
    parsed.sensorData.ossd2Status = cp_packet[21U];
    parsed.sensorData.warning1Status = cp_packet[22U];
    parsed.sensorData.warning2Status = cp_packet[23U];
    parsed.sensorData.ossd3Status = cp_packet[24U];
    parsed.sensorData.ossd4Status = cp_packet[25U];
    // \~japanese Reserved[26]は保存しない。後続項目の固定位置は変えない。
    // \~english Omit Reserved[26] without changing the fixed offsets of following fields.
    parsed.sensorData.mutingOverrideStateProtectionZone1 = cp_packet[27U];
    parsed.sensorData.mutingOverrideStateProtectionZone2 = cp_packet[28U];
    parsed.sensorData.resetRequestProtectionZone1 = cp_packet[29U];
    parsed.sensorData.resetRequestProtectionZone2 = cp_packet[30U];
    parsed.sensorData.standbyStatus = cp_packet[37U];
    parsed.sensorData.contaminationWarning = cp_packet[38U];
    parsed.sensorData.encoderInputPatternNumber = cp_packet[39U];
    parsed.etx = cp_packet[46U];
    result = parsed;
    return PARSE_RESULT_T::SUCCESS;
}

StatusParser::StatusParser(void) noexcept {}

} // namespace Internal
} // namespace UamUdpLib
