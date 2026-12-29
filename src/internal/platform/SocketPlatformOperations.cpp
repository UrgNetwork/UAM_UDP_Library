#include "internal/platform/SocketPlatform.h"

namespace UamUdpLib
{
namespace Internal
{

SocketPlatform::SocketPlatform(void) noexcept
#if defined(_WIN32) // _WIN32
    : m_handle(INVALID_SOCKET)
    , m_hasStartup(false)
#else // _WIN32
    : m_handle(-1)
#endif // _WIN32
    , m_sensorAddress{}
{
}

SocketPlatform::~SocketPlatform(void) noexcept
{
    // \~japanese 破棄時は失敗を返せないため、Close内のエラー記録に任せる。
    // \~english Destruction cannot return a failure. Close records any error.
    static_cast<void>(Close());
}

SOCKET_OPEN_RESULT_T SocketPlatform::Open(const char *cp_sensorIp,
                                          const uint16_t c_localPort) noexcept
{
    return OpenNative(cp_sensorIp, c_localPort);
}

SOCKET_IO_RESULT_T SocketPlatform::WaitReadable(const int32_t c_timeoutMs)
{
    return WaitReadableNative(c_timeoutMs);
}

SOCKET_IO_RESULT_T SocketPlatform::ReceiveOnce(uint8_t *p_data,
                                               const uint32_t c_capacity,
                                               IPV4_ADDRESS_T *p_source) noexcept
{
    return ReceiveOnceNative(p_data, c_capacity, p_source);
}

SOCKET_IO_RESULT_T SocketPlatform::SendOnce(const uint8_t *cp_data, const uint32_t c_size)
{
    return SendOnceNative(cp_data, c_size);
}

bool SocketPlatform::Close(void) noexcept
{
    return CloseNative();
}

bool SocketPlatform::IsOpen(void) const noexcept
{
    return IsNativeOpen();
}

IPV4_ADDRESS_T SocketPlatform::GetSensorAddress(void) const noexcept
{
    return GetNativeSensorAddress();
}

} // namespace Internal
} // namespace UamUdpLib
