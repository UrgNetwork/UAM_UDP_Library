#include "ReceiveRingBuffer.h"

#include <algorithm>
#include <cstring>

namespace UamUdpLib
{
namespace Internal
{

ReceiveRingBuffer::ReceiveRingBuffer(void)
    : m_storage{}
    , m_startPosition(0U)
    , m_endPosition(0U)
{}

void ReceiveRingBuffer::Clear(void)
{
    m_startPosition = 0U;
    m_endPosition = 0U;
}

uint32_t ReceiveRingBuffer::GetCapacity(void) const
{
    return static_cast<uint32_t>(m_storage.size());
}

uint32_t ReceiveRingBuffer::GetSize(void) const
{
    if (m_endPosition >= m_startPosition) {
        return m_endPosition - m_startPosition;
    } else {
        return GetCapacity() - m_startPosition + m_endPosition;
    }
}

uint32_t ReceiveRingBuffer::GetFreeSize(void) const
{
    return GetCapacity() - GetSize();
}

bool ReceiveRingBuffer::Push(const uint8_t *cp_data, const uint32_t c_size)
{
    if (cp_data == nullptr) {
        return false;
    }
    if (c_size >= GetFreeSize()) {
        return false;
    }

    // \~japanese 配列の末尾までコピーし、残りがある場合だけ先頭に折り返す。
    // \~english Copy up to the end of the array, then wrap to the start only if bytes remain.
    const uint32_t c_firstSize = std::min(c_size, GetCapacity() - m_endPosition);
    std::memcpy(m_storage.data() + m_endPosition, cp_data, static_cast<std::size_t>(c_firstSize));
    if (c_firstSize < c_size) {
        std::memcpy(m_storage.data(), cp_data + c_firstSize,
                    static_cast<std::size_t>(c_size - c_firstSize));
    }

    m_endPosition = GetPosition(GetSize() + c_size);
    return true;
}

bool ReceiveRingBuffer::Peek(const uint32_t c_offset, uint8_t *p_data, const uint32_t c_size) const
{
    if (p_data == nullptr || c_offset >= GetSize() || c_size > GetSize() - c_offset) {
        // \~japanese 引数が不正な場合はfalseを返す。
        // \~english Return false for invalid arguments.
        return false;
    }
    // \~japanese 配列末尾までを出力し、残りがあれば配列先頭から出力先の続きにコピーする。
    // \~english Copy up to the end of storage, then append any remaining bytes from the start of storage.
    const uint32_t c_readPosition = GetPosition(c_offset);
    const uint32_t c_firstSize = std::min(c_size, GetCapacity() - c_readPosition);
    std::memcpy(p_data, m_storage.data() + c_readPosition, static_cast<std::size_t>(c_firstSize));
    if (c_firstSize < c_size) {
        // \~japanese 配列先頭から残りをコピーする。
        // \~english Copy any remaining bytes from the start of storage.
        std::memcpy(p_data + c_firstSize, m_storage.data(),
                    static_cast<std::size_t>(c_size - c_firstSize));
    }
    return true;
}

bool ReceiveRingBuffer::Pop(uint8_t *p_data, const uint32_t c_size)
{
    // \~japanese 先頭から指定バイト数をコピーし、その分を消費する。
    // \~english Copy the specified number of leading bytes and consume them.
    if (!Peek(0U, p_data, c_size)) {
        return false;
    }
    Discard(c_size);
    return true;
}

void ReceiveRingBuffer::Discard(const uint32_t c_size)
{
    if (c_size > GetSize()) {
        m_startPosition = m_endPosition;
    } else {
        m_startPosition = GetPosition(c_size);
    }
    return;
}

uint32_t ReceiveRingBuffer::GetPosition(const uint32_t c_offset) const
{
    // \~japanese 両項は容量以下なので、和はuint32_tの範囲内。
    // \~japanese 配列末尾を最大1回またぐため、容量を1回引けばよい。
    // \~english Both terms are bounded by capacity, so their sum fits uint32_t.
    // \~english At most one wrap occurs; subtracting capacity once is sufficient.
    uint32_t position = m_startPosition + c_offset;
    const uint32_t c_capacity = GetCapacity();

    if (position >= c_capacity) {
        position -= c_capacity;
    }

    return position;
}

} // namespace Internal
} // namespace UamUdpLib
