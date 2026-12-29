#ifndef UAM_UDP_LIBRARY_SRC_INTERNAL_PROTOCOL_WIRE_READER_H // UAM_UDP_LIBRARY_SRC_INTERNAL_PROTOCOL_WIRE_READER_H
#define UAM_UDP_LIBRARY_SRC_INTERNAL_PROTOCOL_WIRE_READER_H

#include <cstddef>
#include <stdint.h>
#include <stdbool.h>

namespace UamUdpLib
{
namespace Internal
{

/// \~japanese 範囲を確認して受信バイトを整数へ復元する。全関数は失敗時に出力を変更しない。
/// \~english Decode received bytes after bounds checks; all functions preserve output on failure.
/// \~
class PacketReader
{
public:
    /// \~japanese
    /// \brief 1〜4文字のASCII Hexを読む。大文字と小文字を許可する。
    /// \param cp_data NULL不可の呼出し側所有バイト列。
    /// \param c_size バイト列の総byte数。
    /// \param c_offset 読み始めるbyte位置。
    /// \param c_digitCount ASCII文字数、1〜4。
    /// \param value 成功時の復元値。
    /// \return 範囲と文字が有効ならtrue。
    /// \~english
    /// \brief Read one through four ASCII hexadecimal characters, accepting either letter case.
    /// \param cp_data Non-null caller-owned bytes.
    /// \param c_size Total byte count.
    /// \param c_offset Starting byte offset.
    /// \param c_digitCount ASCII character count, one through four.
    /// \param value Decoded value on success.
    /// \return True for a valid range and characters.
    /// \~
    static bool ReadHex(const uint8_t *cp_data,
                        std::size_t c_size,
                        std::size_t c_offset,
                        std::size_t c_digitCount,
                        uint16_t &value) noexcept;

    /// \~japanese
    /// \brief ビッグエンディアンの16bit Binary値をPCのバイト順に依存せず読む。
    /// \param cp_data NULL不可の呼出し側所有バイト列。
    /// \param c_size 総byte数。
    /// \param c_offset 2byte値の開始位置。
    /// \param value 成功時の復元値。
    /// \return 入力がNULLでなく、読み取る範囲が有効ならtrue。
    /// \~english
    /// \brief Read a big-endian 16-bit binary value independently of the PC byte order.
    /// \param cp_data Non-null caller-owned bytes.
    /// \param c_size Total byte count.
    /// \param c_offset Starting offset of the two-byte value.
    /// \param value Decoded value on success.
    /// \return True if input is non-null and the read range is valid.
    /// \~
    static bool Read16(const uint8_t *cp_data,
                       std::size_t c_size,
                       std::size_t c_offset,
                       uint16_t &value) noexcept;

    /// \~japanese
    /// \brief ビッグエンディアンの32bit Binary値をPCのバイト順に依存せず読む。
    /// \param cp_data NULL不可の呼出し側所有バイト列。
    /// \param c_size 総byte数。
    /// \param c_offset 4byte値の開始位置。
    /// \param value 成功時の復元値。
    /// \return 入力がNULLでなく、読み取る範囲が有効ならtrue。
    /// \~english
    /// \brief Read a big-endian 32-bit binary value independently of the PC byte order.
    /// \param cp_data Non-null caller-owned bytes.
    /// \param c_size Total byte count.
    /// \param c_offset Starting offset of the four-byte value.
    /// \param value Decoded value on success.
    /// \return True if input is non-null and the read range is valid.
    /// \~
    static bool Read32(const uint8_t *cp_data,
                       std::size_t c_size,
                       std::size_t c_offset,
                       uint32_t &value) noexcept;

    /// \~japanese
    /// \brief UR00〜03のヘッダからコマンド番号だけを読む。CRCは検査しない。
    /// \param cp_packet NULL不可の呼出し側所有バイト列。
    /// \param c_packetSize 総byte数。
    /// \param commandNumber 成功時に0〜3。
    /// \return 9byte以上ありURとSubHeaderが正しければtrue。
    /// \~english
    /// \brief Read only the command number from a UR00-03 header without checking CRC.
    /// \param cp_packet Non-null caller-owned bytes.
    /// \param c_packetSize Total byte count.
    /// \param commandNumber Zero through three on success.
    /// \return True if at least nine bytes exist and UR and SubHeader are valid.
    /// \~
    static bool GetCommandNumber(const uint8_t *cp_packet,
                                 std::size_t c_packetSize,
                                 uint8_t &commandNumber) noexcept;

    /// \~japanese
    /// \brief 外形と分割番号を確認してMessage IDを読む。CRC不正時のContext破棄にも使う。
    /// \param cp_packet NULL不可の呼出し側所有バイト列。
    /// \param c_packetSize 総byte数。16byte受理応答は対象外。
    /// \param messageId 成功時に1〜65535のID。
    /// \return 外形と分割番号が有効ならtrue。CRCは検査しない。
    /// \details CRC不正時はID自体の正しさも保証しない。Contextの破棄には読み取れた申告IDを使う。
    /// \~english
    /// \brief Read Message ID after envelope and fragment checks, including for context disposal after bad CRC.
    /// \param cp_packet Non-null caller-owned bytes.
    /// \param c_packetSize Total byte count; 16-byte acknowledgments are excluded.
    /// \param messageId Message ID from 1 through 65535 on success.
    /// \return True for a valid envelope and fragment number; CRC is not checked.
    /// \details Bad CRC also leaves the ID untrusted; use the readable claimed ID for context disposal.
    /// \~
    static bool
    GetMessageId(const uint8_t *cp_packet, std::size_t c_packetSize, uint16_t &messageId) noexcept;

    /// \~japanese
    /// \brief 分割情報が不正でも、外形が保たれた伝文から申告IDを読む。
    /// \param cp_packet NULL不可の呼出し側所有バイト列。
    /// \param c_packetSize 総byte数。22byte未満や受理応答は対象外。
    /// \param messageId 成功時だけ1〜65535のIDに更新する。
    /// \return 外形、Length、UR番号、IDが有効ならtrue。CRCは検査しない。
    /// \details CRCの成否は別途検査する。CRC不正時も読み取れた申告IDのContextを破棄する。
    /// \~english
    /// \brief Read a claimed ID from an intact envelope even if fragment metadata is invalid.
    /// \param cp_packet Non-null caller-owned bytes.
    /// \param c_packetSize Total bytes; exclude acknowledgments and inputs shorter than 22 bytes.
    /// \param messageId Updated to an ID from 1 through 65535 only on success.
    /// \return True for a valid envelope, Length, UR number, and ID; CRC is not checked.
    /// \details Check CRC separately. Even with bad CRC, discard the context for the readable claimed ID.
    /// \~
    static bool GetClaimedMessageId(const uint8_t *cp_packet,
                                    std::size_t c_packetSize,
                                    uint16_t &messageId) noexcept;
};

} // namespace Internal
} // namespace UamUdpLib

#endif // UAM_UDP_LIBRARY_SRC_INTERNAL_PROTOCOL_WIRE_READER_H
