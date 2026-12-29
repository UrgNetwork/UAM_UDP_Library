#ifndef UAM_UDP_LIBRARY_INTERNAL_RECEIVE_RING_BUFFER_H // UAM_UDP_LIBRARY_INTERNAL_RECEIVE_RING_BUFFER_H
#define UAM_UDP_LIBRARY_INTERNAL_RECEIVE_RING_BUFFER_H

#include <array>
#include <cstddef>
#include <stdint.h>
#include <stdbool.h>

namespace UamUdpLib
{
namespace Internal
{

/// \~japanese
/// \brief 受信バイト列を到着順に保持する固定容量リングバッファ。
/// \~english
/// \brief Fixed-capacity ring buffer holding received bytes in arrival order.
/// \~
class ReceiveRingBuffer final
{
public:
    /// \~japanese
    /// \brief 保存領域をゼロ初期化し、空の状態にする。
    /// \~english
    /// \brief Zero-initialize storage and create an empty buffer.
    /// \~
    ReceiveRingBuffer(void);

    /// \~japanese
    /// \brief 全保持データを破棄する。
    /// \~english
    /// \brief Discard all retained data.
    /// \~
    void Clear(void);

    /// \~japanese
    /// \brief 保存できる最大バイト数を返す。
    /// \return 固定容量のバイト131072。
    /// \~english
    /// \brief Return the maximum number of bytes that can be stored.
    /// \return Fixed capacity of 131072 bytes.
    /// \~
    uint32_t GetCapacity(void) const;

    /// \~japanese
    /// \brief 現在保持しているバイト数を返す。
    /// \return 0からGetCapacity()までの保持バイト数。
    /// \~english
    /// \brief Return the number of retained bytes.
    /// \return Retained byte count from zero through GetCapacity().
    /// \~
    uint32_t GetSize(void) const;

    /// \~japanese
    /// \brief 追加保存できるバイト数を返す。
    /// \return 容量から保持バイト数を引いた値。
    /// \~english
    /// \brief Return the number of bytes available for appending.
    /// \return Capacity minus the retained byte count.
    /// \~
    uint32_t GetFreeSize(void) const;

    /// \~japanese
    /// \brief 指定した全バイトを末尾へコピーする。
    /// \param cp_data 呼出し中有効な読出し領域。NULL不可。
    /// c_sizeバイト以上を読み出せること。
    /// \param c_size 追記するバイト数。
    /// \return 全量保存でtrue。NULLまたは容量不足でfalseを返す。
    /// \~english
    /// \brief Copy all specified bytes to the end of the retained data.
    /// \param cp_data Readable storage valid during the call; NULL is not permitted.
    /// At least c_size bytes must be readable.
    /// \param c_size Number of bytes to append.
    /// \return True if all bytes are stored. False for NULL or insufficient space.
    /// \~
    bool Push(const uint8_t *cp_data, uint32_t c_size);

    /// \~japanese
    /// \brief 保持データを消費せず、指定位置からコピーする。
    /// \param c_offset 保持データの先頭を0とする読出し位置。
    /// \param p_data 呼出し側の書込み領域。NULL不可。参照は保持しない。
    /// \param c_size コピーするバイト数。
    /// \return 全量コピーでtrue。NULL、範囲外、出力容量不足ではfalse。
    /// \~english
    /// \brief Copy from the specified position without consuming retained data.
    /// \param c_offset Read offset relative to the first retained byte.
    /// \param p_data Caller-owned writable storage; NULL is not permitted.
    /// No reference is retained.
    /// \param c_size Number of bytes to copy.
    /// \return True if all bytes are copied. False for NULL, an invalid range,
    /// or insufficient output capacity.
    /// \~
    bool Peek(uint32_t c_offset, uint8_t *p_data, uint32_t c_size) const;

    /// \~japanese
    /// \brief 先頭から指定バイト数をコピーし、その分を消費する。
    /// \param p_data 呼出し側の書込み領域。NULL不可。
    /// \param c_size 取り出すバイト数。
    /// \return 全量取出しでtrue。NULL、データ不足、出力容量不足ではfalse。
    /// 失敗時は内部状態と出力先を変更しない。
    /// \~english
    /// \brief Copy the specified number of leading bytes and consume them.
    /// \param p_data Caller-owned writable storage. NULL is not permitted.
    /// \param c_size Number of bytes to read.
    /// \return True if all requested bytes are read. False for NULL,
    /// insufficient retained data, or insufficient output capacity.
    /// Leave internal state and output unchanged on failure.
    /// \~
    bool Pop(uint8_t *p_data, uint32_t c_size);

    /// \~japanese
    /// \brief 先頭から指定バイト数を破棄する。
    /// \param c_size 破棄するバイト数。現在の保持量より多い場合はバッファをクリアする。
    /// \~english
    /// \brief Discard the specified number of leading bytes.
    /// \param c_size Number of bytes to discard. If it exceeds the number of retained bytes, clear the buffer.
    /// \~
    void Discard(uint32_t c_size);

private:
    /// \~japanese
    /// \brief 論理位置を保存配列の添字へ変換する。
    /// \param c_offset 先頭からの位置。内部呼出しで容量以下を保証する。
    /// \return 0以上、容量未満の配列添字。
    /// \~english
    /// \brief Convert a logical position to an index in the storage array.
    /// \param c_offset Offset from the first byte. Internal callers guarantee
    /// that it does not exceed capacity.
    /// \return Array index from zero up to, but excluding, capacity.
    /// \~
    uint32_t GetPosition(uint32_t c_offset) const;

    /// \~japanese 最大131072バイトを保持する。
    /// \~english Store up to 131072-byte UDP reception.
    /// \~
    std::array<uint8_t, 131072> m_storage;

    /// \~japanese 最初の保持バイトの配列添字。
    /// \~english Array index of the first retained byte.
    /// \~
    uint32_t m_startPosition;

    /// \~japanese バッファの末尾。
    /// \~english Index of the end of the buffer.
    /// \~
    uint32_t m_endPosition;
};

} // namespace Internal
} // namespace UamUdpLib

#endif // UAM_UDP_LIBRARY_INTERNAL_RECEIVE_RING_BUFFER_H