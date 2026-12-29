#include "internal/diagnostics/ConsoleError.h"

#include <cstdio>

namespace UamUdpLib
{
namespace Internal
{

void WriteConsoleError(const char *cp_message) noexcept
{
#if UAM_ENABLE_CONSOLE_ERRORS
    if (cp_message != nullptr) {
        static_cast<void>(std::fputs(cp_message, stderr));
    }
#else  // UAM_ENABLE_CONSOLE_ERRORS
    static_cast<void>(cp_message);
#endif // UAM_ENABLE_CONSOLE_ERRORS
}

} // namespace Internal
} // namespace UamUdpLib
