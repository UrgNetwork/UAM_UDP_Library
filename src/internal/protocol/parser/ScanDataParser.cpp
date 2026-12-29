#include "internal/protocol/parser/ScanDataParser.h"
#include "internal/protocol/PacketValidator.h"
#include "internal/protocol/PacketReader.h"

#include <array>
#include <cstddef>
#include <new>
#include <stdexcept>

namespace UamUdpLib
{
namespace Internal
{
namespace
{

/// \~japanese 所有しない計測分割への参照。Parse呼出し中だけ有効で、0と1は使用しない。
/// \~english Non-owning measurement fragment references, valid only during Parse; indices zero and one are unused.
/// \~
using ORDERED_PACKETS_T = std::array<const std::vector<uint8_t> *, 6U>;

/// \~japanese
/// \brief 添付仕様のコマンドと分割番号から開始Stepと点数を得る。
/// \param c_commandNumber 検証済みの0〜2。
/// \param c_fragment 検証済みの2〜Total。
/// \param startStep 復元する開始Step。
/// \param sampleCount 復元する点数。
/// \~english
/// \brief Use the protocol specification to find the starting step and sample count for a command and fragment number.
/// \param c_commandNumber Validated command number from 0 to 2.
/// \param c_fragment Validated fragment number from 2 to Total.
/// \param startStep Decoded starting step.
/// \param sampleCount Decoded sample count.
/// \~
void GetFragmentLayout(const uint8_t c_commandNumber,
                       const uint8_t c_fragment,
                       uint16_t &startStep,
                       uint16_t &sampleCount) noexcept
{
    const uint32_t c_fragmentIndex = static_cast<uint32_t>(c_fragment) - 2U;
    if (c_commandNumber == 1U) {
        startStep = static_cast<uint16_t>(c_fragmentIndex * 350U);
        sampleCount = c_fragment == 5U ? static_cast<uint16_t>(31U) : static_cast<uint16_t>(350U);
    } else if (c_commandNumber == 0U) {
        startStep = static_cast<uint16_t>(c_fragmentIndex * 700U);
        sampleCount = c_fragment == 3U ? static_cast<uint16_t>(381U) : static_cast<uint16_t>(700U);
    } else {
        startStep = static_cast<uint16_t>(c_fragmentIndex * 700U);
        sampleCount = c_fragment == 5U ? static_cast<uint16_t>(61U) : static_cast<uint16_t>(700U);
    }
}

/// \~japanese
/// \brief 1分割の点数・開始Stepを検査する。センサ値の単位は変更しない。
/// \param c_packet 共通検証済みの計測分割。
/// \param c_commandNumber 検証済みコマンド0〜2。
/// \return 固有配置の検証結果。
/// \~english
/// \brief Check one fragment's sample count and start step without changing sensor units.
/// \param c_packet Measurement fragment that passed common validation.
/// \param c_commandNumber Validated command zero through two.
/// \return Payload layout validation result.
/// \~
PARSE_RESULT_T ValidatePayload(const std::vector<uint8_t> &c_packet,
                               const uint8_t c_commandNumber) noexcept
{
    uint16_t expectedStart = 0U;
    uint16_t expectedCount = 0U;
    GetFragmentLayout(c_commandNumber, c_packet[14U], expectedStart, expectedCount);
    uint16_t startStep = 0U;
    if (!PacketReader::Read16(c_packet.data(), c_packet.size(), 15U, startStep) ||
        startStep != expectedStart) {
        return PARSE_RESULT_T::FORMAT_ERROR;
    }
    return PARSE_RESULT_T::SUCCESS;
}

/// \~japanese
/// \brief 検証済み分割を確保済みスキャン領域へ復元する。
/// \param c_packet 全検証済みの計測分割。
/// \param parsed 必要点数を確保済みの一時スキャン。
/// \return 全値を復元できればtrue。失敗時の一時スキャンは呼出し側が破棄する。
/// \~english
/// \brief Decode a validated fragment into preallocated scan storage.
/// \param c_packet Fully validated measurement fragment.
/// \param parsed Temporary scan already allocated to the required sample counts.
/// \return True if all values decode; the caller discards the temporary scan on failure.
/// \~
bool DecodePayload(const std::vector<uint8_t> &c_packet, SCAN_DATA_T &parsed) noexcept
{
    uint16_t startStep = 0U;
    uint16_t sampleCount = 0U;
    GetFragmentLayout(parsed.commandNumber, c_packet[14U], startStep, sampleCount);
    const std::size_t c_count = static_cast<std::size_t>(sampleCount);
    const std::size_t c_start = static_cast<std::size_t>(startStep);
    const std::size_t c_levelOffset = 17U + c_count * 2U;
    for (std::size_t index = 0U; index < c_count; ++index) {
        if (!PacketReader::Read16(c_packet.data(), c_packet.size(), 17U + index * 2U,
                                  parsed.distance[c_start + index])) {
            return false;
        }
        // \~japanese UR01のLevelは距離の後の別ブロックにある。交互配置ではない。
        // \~english UR01 Level values occupy a separate block after distances, rather than alternating.
        if (parsed.commandNumber == 1U) {
            if (!PacketReader::Read16(c_packet.data(), c_packet.size(), c_levelOffset + index * 2U,
                                      parsed.level[c_start + index])) {
                return false;
            }
        }
    }
    return true;
}

} // namespace

PARSE_RESULT_T ScanDataParser::Parse(const PACKET_LIST_T &c_packets, SCAN_DATA_T &result)
{
    if (c_packets.empty()) {
        return PARSE_RESULT_T::INVALID_ARGUMENT;
    }
    ORDERED_PACKETS_T orderedPackets{};
    SCAN_DATA_T parsed{};
    uint8_t totalFragments = 0U;
    bool firstPacket = true;
    for (const std::vector<uint8_t> &c_packet : c_packets) {
        if (c_packet[14U] < 2U) {
            return PARSE_RESULT_T::INVALID_FRAGMENT_NUMBER;
        }
        uint8_t commandNumber = 0U;
        uint16_t messageId = 0U;
        if (!PacketReader::GetCommandNumber(c_packet.data(), c_packet.size(), commandNumber) ||
            !PacketReader::GetMessageId(c_packet.data(), c_packet.size(), messageId)) {
            return PARSE_RESULT_T::FORMAT_ERROR;
        }
        if (firstPacket) {
            parsed.messageId = messageId;
            parsed.commandNumber = commandNumber;
            totalFragments = c_packet[13U];
            firstPacket = false;
        } else {
            if (parsed.messageId != messageId || parsed.commandNumber != commandNumber ||
                totalFragments != c_packet[13U]) {
                return PARSE_RESULT_T::FORMAT_ERROR;
            }
        }
        const std::size_t c_fragment = static_cast<std::size_t>(c_packet[14U]);
        if (orderedPackets[c_fragment] != nullptr) {
            return PARSE_RESULT_T::INVALID_FRAGMENT_NUMBER;
        }
        const PARSE_RESULT_T c_payloadResult = ValidatePayload(c_packet, commandNumber);
        if (c_payloadResult != PARSE_RESULT_T::SUCCESS) {
            return c_payloadResult;
        }
        orderedPackets[c_fragment] = &c_packet;
    }
    if (c_packets.size() != static_cast<std::size_t>(totalFragments) - 1U) {
        return PARSE_RESULT_T::INVALID_FRAGMENT_NUMBER;
    }
    for (std::size_t fragment = 2U; fragment <= static_cast<std::size_t>(totalFragments);
         ++fragment) {
        if (orderedPackets[fragment] == nullptr) {
            return PARSE_RESULT_T::INVALID_FRAGMENT_NUMBER;
        }
    }
    const std::size_t c_pointCount = parsed.commandNumber == 2U ? 2161U : 1081U;
    try {
        parsed.distance.resize(c_pointCount, 0U);
        if (parsed.commandNumber == 1U) {
            parsed.level.resize(c_pointCount, 0U);
        }
    } catch (const std::bad_alloc &) {
        // \~japanese 添付仕様の7結果を増やさず、内部資源不足をINVALID_ARGUMENTへ変換する。
        // \~english Preserve the seven specified results by mapping internal resource failure to INVALID_ARGUMENT.
        return PARSE_RESULT_T::INVALID_ARGUMENT;
    } catch (const std::length_error &) {
        return PARSE_RESULT_T::INVALID_ARGUMENT;
    }

    for (std::size_t fragment = 2U; fragment <= static_cast<std::size_t>(totalFragments);
         ++fragment) {
        const std::vector<uint8_t> *cp_packet = orderedPackets[fragment];
        if (cp_packet == nullptr || !DecodePayload(*cp_packet, parsed)) {
            return PARSE_RESULT_T::FORMAT_ERROR;
        }
    }

    // \~japanese 全検査と復元の成功後だけ所有領域を入れ替える。以前の領域は一時変数が解放する。
    // \~english Swap owned storage only after all checks and decoding succeed; temporary storage releases previous buffers.
    result.messageId = parsed.messageId;
    result.commandNumber = parsed.commandNumber;
    result.distance.swap(parsed.distance);
    result.level.swap(parsed.level);
    return PARSE_RESULT_T::SUCCESS;
}

ScanDataParser::ScanDataParser(void) noexcept {}

} // namespace Internal
} // namespace UamUdpLib
