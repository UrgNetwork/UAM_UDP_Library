#ifndef UAM_UDP_LIBRARY_SRC_INTERNAL_PROTOCOL_SCAN_CONTEXT_MANAGER_H // UAM_UDP_LIBRARY_SRC_INTERNAL_PROTOCOL_SCAN_CONTEXT_MANAGER_H
#define UAM_UDP_LIBRARY_SRC_INTERNAL_PROTOCOL_SCAN_CONTEXT_MANAGER_H

#include <array>
#include <chrono>
#include <cstdint>
#include <unordered_map>
#include <vector>

#include "internal/protocol/parser/ParserTypes.h"

namespace UamUdpLib
{
namespace Internal
{

/// \~japanese 分割の登録結果。 \~english Fragment registration result. \~
enum class CONTEXT_RESULT_T : uint8_t { INCOMPLETE, COMPLETE, DUPLICATE_FRAGMENT, INVALID_PACKET };

/// \~japanese 共通のMessage IDのパケットを保存する構造体。 \~english Stores packets that share a Message ID. \~
struct SCAN_CONTEXT_T {
    /// \~japanese \brief 空のコンテキストを初期化する。
    /// \~english \brief Initialize an empty context. \~
    SCAN_CONTEXT_T(void);

    uint16_t messageId;
    /// \~japanese UR番号（0～2）。 \~english UR number (0 to 2). \~
    uint8_t commandNumber;
    /// \~japanese 状態分割を含む総数（3または5）。 \~english Total fragments including status (3 or 5). \~
    uint8_t totalFragments;
    /// \~japanese 分割番号2～5を添字とする生データ。 \~english Raw data indexed by fragment numbers 2 to 5. \~
    std::array<std::vector<uint8_t>, 6U> packets;
    /// \~japanese 受信済みの計測分割数。 \~english Number of measurement fragments received. \~
    std::size_t receivedCount;
    /// \~japanese 最初の計測分割のPC受信時刻。 \~english PC receive time of the first measurement fragment. \~
    std::chrono::steady_clock::time_point startTime;
};

/// \~japanese \brief 未完成スキャンをMessage IDと分割番号で管理する。
/// \~english \brief Track incomplete scans by Message ID and fragment number. \~
class ScanContextManager
{
public:
    /// \~japanese \brief 空の領域を作る。
    /// \~english \brief Create empty storage. \~
    ScanContextManager(void);

    /// \~japanese \brief 全コンテキストを解放する。
    /// \~english \brief Release all contexts. \~
    ~ScanContextManager(void) noexcept;

    /// \~japanese
    /// \brief 計測分割を保存し、揃った分割を番号順に取り出す。
    /// \pre 共通検証済みの計測分割を渡す。
    /// \param cp_packet 呼出し側が所有する非NULLデータ。呼出し中はc_packetSizeバイトを読み取れること。
    /// \param c_packetSize 1データグラムの総バイト数。
    /// \param c_receivedAt PC受信時刻。
    /// \param completedPackets 呼出し側の出力。COMPLETE時に計測分割で置き換える。
    /// \param parseResult INVALID_PACKET時に設定する解析結果。
    /// \return 未完成、完成、重複、不正のいずれか。
    /// \details 重複や分割情報の不一致で該当コンテキストを破棄する。確保時の例外は呼出し側に伝わる。
    /// \~english
    /// \brief Store a measurement fragment and retrieve the completed fragments in number order.
    /// \pre Pass a measurement fragment that has passed common validation.
    /// \param cp_packet Non-NULL caller-owned data with c_packetSize bytes readable during the call.
    /// \param c_packetSize Total bytes in one datagram.
    /// \param c_receivedAt PC receive time.
    /// \param completedPackets Caller-owned output replaced with measurement fragments on COMPLETE.
    /// \param parseResult Parse result set on INVALID_PACKET.
    /// \return Incomplete, complete, duplicate, or invalid.
    /// \details Discard the matching context on a duplicate or inconsistent fragment. Allocation exceptions reach the caller.
    /// \~
    CONTEXT_RESULT_T Add(const uint8_t *cp_packet,
                         const std::size_t c_packetSize,
                         const std::chrono::steady_clock::time_point c_receivedAt,
                         PACKET_LIST_T &completedPackets,
                         PARSE_RESULT_T &parseResult);

    /// \~japanese \brief 全コンテキストを破棄する。
    /// \~english \brief Discard all contexts. \~
    void Clear(void) noexcept;

    /// \~japanese
    /// \brief 指定IDのコンテキストを破棄する。
    /// \param c_messageId 受信データから読み取ったMessage ID。
    /// \~english
    /// \brief Discard the context for the given ID.
    /// \param c_messageId Message ID read from the received data.
    /// \~
    void Discard(const uint16_t c_messageId) noexcept;

    /// \~japanese \return 未完成コンテキストの数。
    /// \~english \return Number of incomplete contexts. \~
    std::size_t GetCount(void) const noexcept;

    /// \~japanese
    /// \brief 最初の計測分割の受信から1000 ms以上経過したコンテキストを削除する。
    /// \param c_now 判定に使う現在の時刻。
    /// \~english
    /// \brief Remove contexts at least 1000 ms after their first measurement fragment arrived.
    /// \param c_now Current time used for expiration.
    /// \~
    void Expire(const std::chrono::steady_clock::time_point c_now) noexcept;

private:
    /// \~japanese Message ID別のコンテキスト。 \~english Contexts keyed by Message ID. \~
    std::unordered_map<uint16_t, SCAN_CONTEXT_T> m_contexts;
};

} // namespace Internal
} // namespace UamUdpLib

#endif // UAM_UDP_LIBRARY_SRC_INTERNAL_PROTOCOL_SCAN_CONTEXT_MANAGER_H
