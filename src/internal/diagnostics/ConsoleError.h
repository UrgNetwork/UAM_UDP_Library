#ifndef UAM_UDP_LIBRARY_SRC_INTERNAL_DIAGNOSTICS_CONSOLE_ERROR_H // UAM_UDP_LIBRARY_SRC_INTERNAL_DIAGNOSTICS_CONSOLE_ERROR_H
#define UAM_UDP_LIBRARY_SRC_INTERNAL_DIAGNOSTICS_CONSOLE_ERROR_H

#ifndef UAM_ENABLE_CONSOLE_ERRORS // UAM_ENABLE_CONSOLE_ERRORS
#define UAM_ENABLE_CONSOLE_ERRORS 1
#endif // UAM_ENABLE_CONSOLE_ERRORS

#if (UAM_ENABLE_CONSOLE_ERRORS != 0) && (UAM_ENABLE_CONSOLE_ERRORS != 1)
#error UAM_ENABLE_CONSOLE_ERRORS must be 0 or 1
#endif // UAM_ENABLE_CONSOLE_ERRORS

namespace UamUdpLib
{
namespace Internal
{

/// \~japanese
/// \brief 設定が有効なら、エラーメッセージを標準エラー出力へ書く。
/// \param cp_message 呼出し中だけ有効なNULL終端文字列。NULLの場合は何もしない。
/// \details 設定が無効な場合も、呼出し側のエラー処理や終了処理には影響しない。
/// \~english
/// \brief Write an error message to standard error when enabled.
/// \param cp_message Null-terminated text valid during the call; do nothing for NULL.
/// \details Disabling output does not affect the caller's error handling or shutdown.
/// \~
void WriteConsoleError(const char *cp_message) noexcept;

} // namespace Internal
} // namespace UamUdpLib

#endif // UAM_UDP_LIBRARY_SRC_INTERNAL_DIAGNOSTICS_CONSOLE_ERROR_H
