#ifndef UAM_UDP_LIBRARY_SRC_INTERNAL_PROTOCOL_REQUEST_BUILDER_H // UAM_UDP_LIBRARY_SRC_INTERNAL_PROTOCOL_REQUEST_BUILDER_H
#define UAM_UDP_LIBRARY_SRC_INTERNAL_PROTOCOL_REQUEST_BUILDER_H

#include <array>
#include <stdint.h>
#include <stdbool.h>

namespace UamUdpLib
{
namespace Internal
{

/// \~japanese 14byteのUR00～03送信要求を保持する固定領域。
/// \~english Fixed storage for a 14-byte UR00 through UR03 request. \~
using UR_REQUEST_T = std::array<uint8_t, 14U>;

/// \~japanese UR00～03の要求伝文を生成するクラス。
/// \~english Class that builds request messages for UR00 through UR03. \~
class RequestBuilder final
{
public:
    /// \~japanese
    /// \brief UR00～03の要求を一度だけ生成し、このオブジェクト内に保持する。
    /// \~english
    /// \brief Build the UR00 through UR03 requests once and retain them in this object.
    /// \~
    RequestBuilder(void) noexcept;
    /// \~japanese
    /// \brief 保持した要求を読み取り専用で返す。
    /// \return このオブジェクトが所有する配列。参照はこのオブジェクトの寿命中だけ有効。
    /// \details 添字0～3はUR00～03に対応する。
    /// \~english
    /// \brief Return the retained requests as read-only data.
    /// \return The array owned by this object; the reference is valid only during this object's lifetime.
    /// \details Indices zero through three correspond to UR00 through UR03.
    /// \~
    const std::array<UR_REQUEST_T, 4U> &GetRequests(void) const noexcept;
    /// \~japanese
    /// \brief UR00～03コマンドの伝文を生成する。
    /// \param c_commandNumber UR番号。0～3。
    /// \param request 呼出し側所有の出力。失敗時は全byteを0にする。
    /// \return UR番号が有効でCRCを計算できればtrue。
    /// \~english
    /// \brief Build a request message for the specified UR command (UR00 through UR03).
    /// \param c_commandNumber UR command number from 0 to 3.
    /// \param request Caller-owned output buffer. Every byte is set to zero on failure.
    /// \return True if the UR command number is valid and the CRC calculation succeeds.
    /// \~
    static bool Build(uint8_t c_commandNumber, UR_REQUEST_T &request) noexcept;

private:
    /// \~japanese 構築時に生成したUR00～03の要求電文。
    /// \~english UR00 through UR03 request messages generated during construction. \~
    std::array<UR_REQUEST_T, 4U> m_requests;
};

} // namespace Internal
} // namespace UamUdpLib

#endif // UAM_UDP_LIBRARY_SRC_INTERNAL_PROTOCOL_REQUEST_BUILDER_H
