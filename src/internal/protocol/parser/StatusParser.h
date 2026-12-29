#ifndef UAM_UDP_LIBRARY_SRC_INTERNAL_PROTOCOL_PARSER_STATUS_PARSER_H // UAM_UDP_LIBRARY_SRC_INTERNAL_PROTOCOL_PARSER_STATUS_PARSER_H
#define UAM_UDP_LIBRARY_SRC_INTERNAL_PROTOCOL_PARSER_STATUS_PARSER_H

#include "Uam/UamDriver.h"
#include "internal/protocol/parser/ParserTypes.h"
#include <array>
#include <cstddef>

namespace UamUdpLib
{
namespace Internal
{

struct PARSED_STATUS_PACKET_T {
    /// \~japanese 検証済みのSTX。 \~english Validated STX. \~
    uint8_t stx;
    /// \~japanese STXとETXを含むbyte数。 \~english Byte count including STX and ETX. \~
    uint16_t length;
    /// \~japanese URのASCII文字列。 \~english ASCII characters for UR. \~
    std::array<uint8_t, 2U> commandHeader;
    /// \~japanese UR番号のASCII文字列。 \~english ASCII characters for the UR number. \~
    std::array<uint8_t, 2U> commandSubHeader;
    /// \~japanese ヘッダのStatus。非0ならStatusCallbackを呼ばない。
    /// \~english Header Status; do not call StatusCallback when nonzero. \~
    uint8_t status;
    /// \~japanese 受信したMessage ID。 \~english Received Message ID. \~
    uint16_t messageId;
    /// \~japanese 状態分割を含む全分割数。 \~english Total fragment count including the status fragment. \~
    uint8_t totalFragments;
    /// \~japanese 状態を表す分割番号1。 \~english Fragment number 1 identifying status. \~
    uint8_t currentFragmentNumber;
    /// \~japanese 検証済みの受信CRC値。 \~english Validated received CRC value. \~
    uint16_t crc;
    /// \~japanese 検証済みのETX。 \~english Validated ETX. \~
    uint8_t etx;
    /// \~japanese 利用者へ渡す状態値。ヘッダのStatusが0の場合だけ通知する。
    /// \~english State values for the user; notify only when header Status is zero. \~
    UamUdpLib::OPERATION_STATUS_PARAMS_T sensorData;
};

class StatusParser
{
public:
    /// \~japanese
    /// \brief 動作状態パケットのパース処理。
    /// \param cp_packet パースするバイト列。
    /// \param c_packetSize 総byte数。47だけを許可する。
    /// \param result 解析した値を格納する構造体。
    /// \return パースの結果。
    /// \details
    /// areaNumberは生値に1を加算し、uint16_tで1〜256を保持する。
    /// lastErrorNumberは生値に0x40を加算した7セグ表示用の値を保持する。
    /// \~english
    /// \brief Parse an operation status packet.
    /// \param cp_packet Bytes to parse.
    /// \param c_packetSize Total size in bytes. Only 47 is accepted.
    /// \param result Structure that receives the parsed values.
    /// \return Result of parsing the packet.
    /// \details
    /// areaNumber stores the raw value plus 1 as a uint16_t in the range 1 to 256.
    /// lastErrorNumber stores the raw value plus 0x40 for seven-segment display.
    /// \~
    static PARSE_RESULT_T Parse(const uint8_t *cp_packet,
                                std::size_t c_packetSize,
                                PARSED_STATUS_PACKET_T &result) noexcept;

private:
    /// \~japanese \brief インスタンスの生成を禁止する。
    /// \~english \brief Prohibit instance construction. \~
    StatusParser(void) noexcept;
};

} // namespace Internal
} // namespace UamUdpLib

#endif // UAM_UDP_LIBRARY_SRC_INTERNAL_PROTOCOL_PARSER_STATUS_PARSER_H
