#ifndef UAM_UDP_LIBRARY_SRC_INTERNAL_PROTOCOL_PACKET_VALIDATOR_H // UAM_UDP_LIBRARY_SRC_INTERNAL_PROTOCOL_PACKET_VALIDATOR_H
#define UAM_UDP_LIBRARY_SRC_INTERNAL_PROTOCOL_PACKET_VALIDATOR_H

#include "internal/protocol/parser/ParserTypes.h"
#include <cstddef>

namespace UamUdpLib
{
namespace Internal
{

/// \~japanese UR応答のフォーマットを検査する。
/// \~english Validate the format of UR replies.
/// \~
class PacketValidator
{
public:
    /// \~japanese
    /// \brief UR00〜03の16byte応答とUR00〜02の分割応答を検査する。
    /// \param cp_packet 呼出し中有効な呼出し側所有の受信バイト列。NULL不可。
    /// \param c_packetSize 総byte数。Lengthと一致する必要がある。
    /// \return 共通検査結果。センサStatusが非0でも形式が正しければSUCCESS。
    /// \details 入力を保存・変更しない。各分割の固有payload配置は各Parserで検査する。
    /// \~english
    /// \brief Validate 16-byte UR00-03 replies and fragmented UR00-02 replies.
    /// \param cp_packet Caller-owned received bytes valid for this call; non-null.
    /// \param c_packetSize Total byte count, which must match Length.
    /// \return Common validation result; a nonzero sensor Status still permits SUCCESS.
    /// \details Do not retain or modify input; individual parsers validate each payload layout.
    /// \~
    static PARSE_RESULT_T ValidatePacket(const uint8_t *cp_packet,
                                         std::size_t c_packetSize) noexcept;

    /// \~japanese
    /// \brief 指定範囲のCRC-16/Kermitを計算する。
    /// \param cp_data 呼出し側所有のNULL不可の入力。フレームから必要範囲を切り出して渡す。
    /// \param c_size 入力byte数。
    /// \param crc 成功時のCRC。失敗時は変更しない。
    /// \return 入力が有効ならtrue。
    /// \~english
    /// \brief Compute CRC-16/Kermit over the supplied range.
    /// \param cp_data Caller-owned non-null input; supply only the intended frame range.
    /// \param c_size Input byte count.
    /// \param crc CRC on success, unchanged on failure.
    /// \return True when input is valid.
    /// \~
    static bool
    CalculateCrc16Kermit(const uint8_t *cp_data, std::size_t c_size, uint16_t &crc) noexcept;
};

} // namespace Internal
} // namespace UamUdpLib

#endif // UAM_UDP_LIBRARY_SRC_INTERNAL_PROTOCOL_PACKET_VALIDATOR_H
