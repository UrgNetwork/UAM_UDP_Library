#include "internal/protocol/ScanContextManager.h"

#include <new>
#include <stdexcept>
#include <utility>

#include "internal/protocol/PacketValidator.h"
#include "internal/protocol/PacketReader.h"

namespace UamUdpLib
{
namespace Internal
{

namespace
{

// \~japanese コンテキストの保持時間（1000ms）。
// \~english Context retention time (1000 ms).
constexpr int64_t sc_contextTimeoutMilliseconds = 1000;

} // namespace

SCAN_CONTEXT_T::SCAN_CONTEXT_T(void)
    : messageId(0U)
    , commandNumber(0U)
    , totalFragments(0U)
    , packets{}
    , receivedCount(0U)
    , startTime()
{}

ScanContextManager::ScanContextManager(void)
    : m_contexts()
{}

ScanContextManager::~ScanContextManager(void) noexcept = default;

CONTEXT_RESULT_T ScanContextManager::Add(const uint8_t *cp_packet,
                                         const std::size_t c_packetSize,
                                         const std::chrono::steady_clock::time_point c_receivedAt,
                                         PACKET_LIST_T &completedPackets,
                                         PARSE_RESULT_T &parseResult)
{
    if (cp_packet == nullptr) {
        parseResult = PARSE_RESULT_T::INVALID_ARGUMENT;
        return CONTEXT_RESULT_T::INVALID_PACKET;
    }
    // \~japanese 分割総数と番号の範囲は共通検証で確認済み。ここでは保存対象を計測分割だけに絞る。
    // \~english Common validation has checked the total count and fragment range; limit storage here to measurement fragments.
    // \~japanese 受理応答と状態番号1は管理対象外。既存Contextの重複や期限にも影響させない。
    // \~english Acknowledgments and status fragment one are excluded and cannot affect existing duplication checks or deadlines.
    if (c_packetSize == static_cast<std::size_t>(16U) || cp_packet[14U] == 1U) {
        parseResult = PARSE_RESULT_T::INVALID_FRAGMENT_NUMBER;
        return CONTEXT_RESULT_T::INVALID_PACKET;
    }

    uint16_t messageId = 0U;
    uint8_t commandNumber = 0U;
    if (!PacketReader::GetMessageId(cp_packet, c_packetSize, messageId) ||
        !PacketReader::GetCommandNumber(cp_packet, c_packetSize, commandNumber)) {
        parseResult = PARSE_RESULT_T::FORMAT_ERROR;
        return CONTEXT_RESULT_T::INVALID_PACKET;
    }
    const uint8_t c_totalFragments = cp_packet[13U];
    const uint8_t c_fragmentNumber = cp_packet[14U];

    auto contextPosition = m_contexts.find(messageId);
    const std::size_t c_fragmentIndex = static_cast<std::size_t>(c_fragmentNumber);
    if (contextPosition != m_contexts.end()) {
        // \~japanese 既存Contextのコマンド番号や件数が異なる場合は、古いContextを破棄して不正扱いとする。
        // \~english If an existing context has a different command number or total count, discard the old context and treat it as invalid.
        const SCAN_CONTEXT_T &c_context = contextPosition->second;
        if (c_context.commandNumber != commandNumber ||
            c_context.totalFragments != c_totalFragments) {
            // \~japanese 異なるコマンド番号や件数のContextを破棄する。 \~english Discard the context with a different command number or total count. \~
            m_contexts.erase(contextPosition);
            parseResult = PARSE_RESULT_T::FORMAT_ERROR;
            return CONTEXT_RESULT_T::INVALID_PACKET;
        }
        if (!c_context.packets[c_fragmentIndex].empty()) {
            m_contexts.erase(contextPosition);
            return CONTEXT_RESULT_T::DUPLICATE_FRAGMENT;
        }
    } else {
        // \~japanese 新規Contextを作る。 \~english Create a new context. \~
        SCAN_CONTEXT_T freshContext{};
        freshContext.messageId = messageId;
        freshContext.commandNumber = commandNumber;
        freshContext.totalFragments = c_totalFragments;
        freshContext.startTime = c_receivedAt;
        contextPosition = m_contexts.emplace(messageId, std::move(freshContext)).first;
    }
    // \~japanese 既存Contextの受信済み件数と番号を確認し、全件揃ったら出力へ移動する。
    // \~english Check the received count and number of an existing context, and move to output when all fragments are present.
    SCAN_CONTEXT_T &context = contextPosition->second;
    context.packets[c_fragmentIndex].assign(cp_packet, cp_packet + c_packetSize);
    ++context.receivedCount;
    const std::size_t c_measurementCount =
        static_cast<std::size_t>(c_totalFragments) - static_cast<std::size_t>(1U);
    if (context.receivedCount != c_measurementCount) {
        return CONTEXT_RESULT_T::INCOMPLETE;
    }

    // \~japanese 完成スキャンの確認は、件数だけでなく2以降の番号をすべて確認する。逆順到着は正常。
    // \~english Check every number from two onward before completion instead of relying on count alone; reversed arrival is normal.
    for (std::size_t fragmentIndex = 2U;
         fragmentIndex <= static_cast<std::size_t>(c_totalFragments); ++fragmentIndex) {
        if (context.packets[fragmentIndex].empty()) {
            m_contexts.erase(contextPosition);
            parseResult = PARSE_RESULT_T::FORMAT_ERROR;
            return CONTEXT_RESULT_T::INVALID_PACKET;
        }
    }

    // \~japanese 移動前に全出力枠を作る。以後は確保を行わず、失敗時は呼出し側の出力を保つ。
    // \~english Create every output slot before moving; no allocation follows, preserving caller output on failure.
    PACKET_LIST_T extractedPackets{};
    extractedPackets.resize(c_measurementCount);
    for (std::size_t fragmentIndex = 2U;
         fragmentIndex <= static_cast<std::size_t>(c_totalFragments); ++fragmentIndex) {
        extractedPackets[fragmentIndex - 2U].swap(context.packets[fragmentIndex]);
    }
    m_contexts.erase(contextPosition);
    completedPackets.swap(extractedPackets);
    return CONTEXT_RESULT_T::COMPLETE;
}

void ScanContextManager::Clear(void) noexcept
{
    m_contexts.clear();
}

void ScanContextManager::Discard(const uint16_t c_messageId) noexcept
{
    if (m_contexts.find(c_messageId) == m_contexts.end()) {
        return;
    }
    m_contexts.erase(c_messageId);
}

std::size_t ScanContextManager::GetCount(void) const noexcept
{
    return m_contexts.size();
}

void ScanContextManager::Expire(const std::chrono::steady_clock::time_point c_now) noexcept
{
    for (auto contextPosition = m_contexts.begin(); contextPosition != m_contexts.end();) {
        // \~japanese 期限切れのContextを1件削除する。
        // \~english Remove one expired context.
        const std::chrono::steady_clock::time_point c_deadline =
            contextPosition->second.startTime +
            std::chrono::milliseconds(sc_contextTimeoutMilliseconds);
        if (c_now >= c_deadline) {
            contextPosition = m_contexts.erase(contextPosition);
        } else {
            ++contextPosition;
        }
    }
    return;
}

} // namespace Internal
} // namespace UamUdpLib
