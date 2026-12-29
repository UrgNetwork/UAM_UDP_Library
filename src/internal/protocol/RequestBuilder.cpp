#include "internal/protocol/RequestBuilder.h"
#include "internal/protocol/PacketValidator.h"

namespace UamUdpLib
{
namespace Internal
{

RequestBuilder::RequestBuilder(void) noexcept
    : m_requests{}
{
    for (uint8_t index = 0U; index < 4U; ++index) {
        // \~japanese 構築時にUR00～03の固定要求を生成する。 \~english Build fixed UR00 through UR03 requests during construction. \~
        static_cast<void>(Build(index, m_requests[static_cast<std::size_t>(index)]));
    }
}

const std::array<UR_REQUEST_T, 4U> &RequestBuilder::GetRequests(void) const noexcept
{
    return m_requests;
}

bool RequestBuilder::Build(const uint8_t c_commandNumber, UR_REQUEST_T &request) noexcept
{
    request = {};
    if (c_commandNumber > 3U) {
        return false;
    }
    // \~japanese 要求にはStatusを置かない。LengthはSTX・CRC・ETXを含む14byteを表す。
    // \~english Requests contain no Status; Length counts all 14 bytes, including STX, CRC and ETX.
    request = {{0x02U, 0x30U, 0x30U, 0x30U, 0x45U, 0x55U, 0x52U, 0x30U,
                static_cast<uint8_t>(0x30U + static_cast<uint32_t>(c_commandNumber)), 0U, 0U, 0U,
                0U, 0x03U}};
    uint16_t crc = 0U;
    if (!PacketValidator::CalculateCrc16Kermit(request.data() + 1U, 8U, crc)) {
        request = {};
        return false;
    }
    // \~japanese CRC自身とSTX・ETXを計算範囲から除き、上位桁から大文字ASCII Hexで格納する。
    // \~english Exclude CRC itself, STX and ETX from calculation and write uppercase ASCII hex from the highest digit.
    for (uint32_t index = 0U; index < 4U; ++index) {
        const uint32_t c_shift = (3U - index) * 4U;
        const uint32_t c_digit = (static_cast<uint32_t>(crc) >> c_shift) & 0x0FU;
        request[9U + static_cast<std::size_t>(index)] =
            static_cast<uint8_t>(c_digit < 10U ? 0x30U + c_digit : 0x41U + c_digit - 10U);
    }
    return true;
}

} // namespace Internal
} // namespace UamUdpLib
