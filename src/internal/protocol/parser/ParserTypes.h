#ifndef UAM_UDP_LIBRARY_SRC_INTERNAL_PROTOCOL_PARSER_PARSER_TYPES_H // UAM_UDP_LIBRARY_SRC_INTERNAL_PROTOCOL_PARSER_PARSER_TYPES_H
#define UAM_UDP_LIBRARY_SRC_INTERNAL_PROTOCOL_PARSER_PARSER_TYPES_H

#include <vector>
#include <stdint.h>

namespace UamUdpLib
{
namespace Internal
{

/// \~japanese メソッド内の解析結果。
/// \~english Method-level parse results.
/// \~
enum class PARSE_RESULT_T : uint8_t {
    /// \~japanese 成功。呼出し側のスキャンを置き換える。
    /// \~english Success; replaces caller-owned scan.
    /// \~
    SUCCESS,
    /// \~japanese 呼出し側の引数が不正。呼出し側のスキャンは置き換えない。
    /// \~english Invalid caller argument; does not replace caller-owned scan.
    /// \~
    INVALID_ARGUMENT,
    /// \~japanese 受信バイト列の長さが不正。呼出し側のスキャンは置き換えない。
    /// \~english Invalid received byte length; does not replace caller-owned scan.
    /// \~
    LENGTH_ERROR,
    /// \~japanese 受信バイト列のCRCが不正。呼出し側のスキャンは置き換えない。
    /// \~english Invalid received byte CRC; does not replace caller-owned scan.
    /// \~
    CRC_ERROR,
    /// \~japanese 受信バイト列のフォーマットが不正。呼出し側のスキャンは置き換えない。
    /// \~english Invalid received byte format; does not replace caller-owned scan.
    /// \~
    FORMAT_ERROR,
    /// \~japanese 受信バイト列のコマンド番号が不正。呼出し側のスキャンは置き換えない。
    /// \~english Invalid received byte command number; does not replace caller-owned scan.
    /// \~
    INVALID_COMMAND,
    /// \~japanese 受信バイト列の分割番号が不正。呼出し側のスキャンは置き換えない。
    /// \~english Invalid received byte fragment number; does not replace caller-owned scan.
    /// \~
    INVALID_FRAGMENT_NUMBER
};

/// \~japanese 完成した1スキャン。vectorは所有する領域を破棄時に解放する。値は単位換算しない。
/// \~english One completed scan; vectors own storage and release it on destruction. Values retain raw units.
/// \~
struct SCAN_DATA_T {
    uint16_t messageId;
    /// \~japanese UR00=0、UR01=1、UR02=2。
    /// \~english UR00=0, UR01=1, UR02=2.
    /// \~
    uint8_t commandNumber;
    uint16_t dataStartStep;
    std::vector<uint16_t> distance;
    /// \~japanese UR01だけ格納する。UR00とUR02は空。
    /// \~english Populated only for UR01; empty for UR00 and UR02.
    /// \~
    std::vector<uint16_t> level;
};

/// \~japanese 分割番号2以降の所有バイト列。要素順は受信順でも番号順でもよい。
/// \~english Owned bytes from fragments two onward; elements may follow arrival order or fragment order.
/// \~
using PACKET_LIST_T = std::vector<std::vector<uint8_t>>;

} // namespace Internal
} // namespace UamUdpLib

#endif // UAM_UDP_LIBRARY_SRC_INTERNAL_PROTOCOL_PARSER_PARSER_TYPES_H
