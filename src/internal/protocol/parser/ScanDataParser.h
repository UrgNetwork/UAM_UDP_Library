#ifndef UAM_UDP_LIBRARY_SRC_INTERNAL_PROTOCOL_PARSER_SCAN_DATA_PARSER_H // UAM_UDP_LIBRARY_SRC_INTERNAL_PROTOCOL_PARSER_SCAN_DATA_PARSER_H
#define UAM_UDP_LIBRARY_SRC_INTERNAL_PROTOCOL_PARSER_SCAN_DATA_PARSER_H

#include "internal/protocol/parser/ParserTypes.h"

namespace UamUdpLib
{
namespace Internal
{

class ScanDataParser
{
public:
    /// \~japanese
    /// \brief パケットリストから1スキャン分のスキャンデータを取得する。
    /// \param c_packets 1スキャン分のパケットリスト。
    /// \param result 完成したスキャンデータを格納する構造体。
    /// \return 検証結果。確保失敗はINVALID_ARGUMENT。
    /// \~english
    /// \brief Reconstruct one scan from the packet list.
    /// \param c_packets List of packets for one scan.
    /// \param result Structure that receives the completed scan data.
    /// \return Validation result. Returns INVALID_ARGUMENT if allocation fails.
    /// \~
    static PARSE_RESULT_T Parse(const PACKET_LIST_T &c_packets, SCAN_DATA_T &result);

private:
    /// \~japanese \brief インスタンスの生成を禁止する。
    /// \~english \brief Prohibit instance construction. \~
    ScanDataParser(void) noexcept;
};

} // namespace Internal
} // namespace UamUdpLib

#endif // UAM_UDP_LIBRARY_SRC_INTERNAL_PROTOCOL_PARSER_SCAN_DATA_PARSER_H
