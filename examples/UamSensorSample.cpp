/// \~japanese
/// \file
/// \brief 公開Driver APIでUR01を3秒間取得し、UR03の応答で停止を確認する利用例。
/// \~english
/// \file
/// \brief Acquire UR01 for three seconds with the public Driver API and confirm stopping with the UR03 reply.
/// \~
#include "Uam/UamDriver.h"
#include <array>
#include <chrono>
#include <cstdio>
#include <exception>
#include <inttypes.h>
#include <stdbool.h>
#include <string>
#include <thread>
#include <vector>

namespace
{

using UamUdpLib::Driver;
using UamUdpLib::ERROR_CATEGORY_T;
using UamUdpLib::ERROR_EVENT_T;
using UamUdpLib::OPERATION_STATUS_PARAMS_T;
using UamUdpLib::SCAN_DATA_T;
using UamUdpLib::SCAN_MODE_T;

/// \~japanese \brief 配列全点を固定文字領域へ追記する。領域不足ではfalseを返す。
/// \param text 呼出し側所有の文字領域。 \param used 使用済みbyte数。 \param c_values 単位換算しない値。
/// \return 末尾の改行まで格納できればtrue。
/// \~english \brief Append every array value to fixed text storage; return false if space runs out.
/// \param text Caller-owned text storage. \param used Bytes already used. \param c_values Values without unit conversion.
/// \return True when all values and the trailing newline fit. \~
bool AppendValues(std::array<char, 65536U> &text,
                  std::size_t &used,
                  const std::vector<uint16_t> &c_values)
{
    for (std::size_t index = 0U; index < c_values.size(); ++index) {
        if (used >= text.size()) {
            return false;
        }
        const int32_t c_written =
            std::snprintf(text.data() + used, text.size() - used, "%s%" PRIu32,
                          index == 0U ? "" : ",", static_cast<uint32_t>(c_values[index]));
        if (c_written < 0 || static_cast<std::size_t>(c_written) >= text.size() - used) {
            return false;
        }
        used += static_cast<std::size_t>(c_written);
    }
    if (used >= text.size()) {
        return false;
    }
    text[used] = '\n';
    ++used;
    return true;
}

/// \~japanese \brief 状態21項目の生値を表示する。 \param c_status 参照は呼出し中だけ有効。センサ時刻を明記する。
/// \~english \brief Print all 21 raw status fields. \param c_status Reference valid during this call only; label sensor time explicitly. \~
void PrintStatus(const OPERATION_STATUS_PARAMS_T &c_status)
{
    const int32_t c_written = std::printf(
        "STATUS operatingMode=%" PRIu32 " areaNumber=%" PRIu32 " errorStatus=%" PRIu32
        " lastErrorNumber=%" PRIu32 " lockoutStatus=%" PRIu32 " ossd1Status=%" PRIu32
        " ossd2Status=%" PRIu32 " warning1Status=%" PRIu32 " warning2Status=%" PRIu32
        " ossd3Status=%" PRIu32 " ossd4Status=%" PRIu32
        " mutingOverrideStateProtectionZone1=%" PRIu32
        " mutingOverrideStateProtectionZone2=%" PRIu32 " resetRequestProtectionZone1=%" PRIu32
        " resetRequestProtectionZone2=%" PRIu32 " encoderVelocity=%" PRIu32
        " sensorTimestampRaw=%" PRIu32 " standbyStatus=%" PRIu32 " contaminationWarning=%" PRIu32
        " encoderInputPatternNumber=%" PRIu32 " encoderAngleVelocity=%" PRIu32 "\n",
        static_cast<uint32_t>(c_status.operatingMode), static_cast<uint32_t>(c_status.areaNumber),
        static_cast<uint32_t>(c_status.errorStatus),
        static_cast<uint32_t>(c_status.lastErrorNumber),
        static_cast<uint32_t>(c_status.lockoutStatus), static_cast<uint32_t>(c_status.ossd1Status),
        static_cast<uint32_t>(c_status.ossd2Status), static_cast<uint32_t>(c_status.warning1Status),
        static_cast<uint32_t>(c_status.warning2Status), static_cast<uint32_t>(c_status.ossd3Status),
        static_cast<uint32_t>(c_status.ossd4Status),
        static_cast<uint32_t>(c_status.mutingOverrideStateProtectionZone1),
        static_cast<uint32_t>(c_status.mutingOverrideStateProtectionZone2),
        static_cast<uint32_t>(c_status.resetRequestProtectionZone1),
        static_cast<uint32_t>(c_status.resetRequestProtectionZone2),
        static_cast<uint32_t>(c_status.encoderVelocity), c_status.timestamp,
        static_cast<uint32_t>(c_status.standbyStatus),
        static_cast<uint32_t>(c_status.contaminationWarning),
        static_cast<uint32_t>(c_status.encoderInputPatternNumber),
        static_cast<uint32_t>(c_status.encoderAngleVelocity));
    if (c_written < 0) {
        static_cast<void>(std::fputs("Status output failed\n", stderr));
    }
}

/// \~japanese
/// \brief UR01の完成スキャンについて、距離とLevelの全点を生値で表示する。
/// \param c_scan 呼出し中だけ有効な完成スキャン。参照は保持しない。
/// \~english
/// \brief Print all raw distance and level values from a completed UR01 scan.
/// \param c_scan Completed scan valid during this call. The reference is never retained.
/// \~
void PrintScan(const SCAN_DATA_T &c_scan)
{
    std::array<char, 65536U> text{};
    const int32_t c_header = std::snprintf(
        text.data(), text.size(),
        "SCAN_COMPLETED UR01 messageId=%" PRIu32 " points=%" PRIu64 "\ndistanceRaw=",
        static_cast<uint32_t>(c_scan.messageId), static_cast<uint64_t>(c_scan.distances.size()));
    if (c_header < 0 || static_cast<std::size_t>(c_header) >= text.size()) {
        static_cast<void>(std::fputs("Scan output failed\n", stderr));
        return;
    }
    std::size_t used = static_cast<std::size_t>(c_header);
    if (!AppendValues(text, used, c_scan.distances)) {
        static_cast<void>(std::fputs("Distance output failed\n", stderr));
        return;
    }
    const int32_t c_label = std::snprintf(text.data() + used, text.size() - used, "levelRaw=");
    if (c_label < 0 || static_cast<std::size_t>(c_label) >= text.size() - used) {
        static_cast<void>(std::fputs("Level output failed\n", stderr));
        return;
    }
    used += static_cast<std::size_t>(c_label);
    if (!AppendValues(text, used, c_scan.levels)) {
        static_cast<void>(std::fputs("Level output failed\n", stderr));
        return;
    }
    // \~japanese 1スキャンをまとめて出力し、点ごとのコンソール呼出しによる遅延を減らす。
    // \~english Write a whole scan at once to reduce delays from per-point console calls.
    if (std::fwrite(text.data(), 1U, used, stdout) != used) {
        static_cast<void>(std::fputs("Scan output failed\n", stderr));
    }
}

/// \~japanese \brief エラーの分類、説明、通知された詳細値をstderrへ表示する。
/// \param c_error 呼出し中だけ有効な通知。messageIdはhasMessageIdがtrueの場合に有効。
/// \~english \brief Print the error category, description and reported details to stderr.
/// \param c_error Notice valid only during this call; messageId is valid when hasMessageId is true. \~
void PrintError(const ERROR_EVENT_T &c_error)
{
    /// \~japanese エラー分類と標準エラー出力に使う文字列リテラルの組。
    /// \~english One error category and its string literals for stderr. \~
    struct ERROR_TEXT_T {
        /// \~japanese 表示対象の分類。 \~english Category to display. \~
        ERROR_CATEGORY_T category;
        /// \~japanese 分類名。 \~english Category name. \~
        const char *cp_name;
        /// \~japanese 分類の説明。 \~english Category description. \~
        const char *cp_description;
    };
    // \~japanese 列挙値を直接照合し、数値が変わっても表示の対応を保つ。
    // \~english Match enumerators directly so numeric changes do not shift the displayed text.
    const std::array<ERROR_TEXT_T, 12U> c_errorTexts{{
        {ERROR_CATEGORY_T::NONE, "NONE", "No error"},
        {ERROR_CATEGORY_T::SEQUENCE_ERROR, "SEQUENCE_ERROR", "Packet loss or sequence anomaly"},
        {ERROR_CATEGORY_T::CRC_ERROR, "CRC_ERROR", "CRC mismatch"},
        {ERROR_CATEGORY_T::HEADER_ERROR, "HEADER_ERROR", "Invalid header"},
        {ERROR_CATEGORY_T::SENSOR_STATUS_ERROR, "SENSOR_STATUS_ERROR", "Sensor reported an error"},
        {ERROR_CATEGORY_T::TIMEOUT, "TIMEOUT", "Timeout"},
        {ERROR_CATEGORY_T::DUPLICATE_PACKET, "DUPLICATE_PACKET", "Duplicate packet"},
        {ERROR_CATEGORY_T::SOCKET_FAILURE, "SOCKET_FAILURE", "Socket error"},
        {ERROR_CATEGORY_T::INVALID_ARGUMENT, "INVALID_ARGUMENT", "Invalid argument"},
        {ERROR_CATEGORY_T::INVALID_STATE, "INVALID_STATE", "Invalid state"},
        {ERROR_CATEGORY_T::OPERATION_FAILURE, "OPERATION_FAILURE", "Operation failed"},
        {ERROR_CATEGORY_T::OS_API_FAILURE, "OS_API_FAILURE", "OS API failure"},
    }};
    const char *cp_name = "UNKNOWN";
    const char *cp_description = "Unknown error category";
    for (const ERROR_TEXT_T &c_text : c_errorTexts) {
        if (c_text.category == c_error.category) {
            cp_name = c_text.cp_name;
            cp_description = c_text.cp_description;
            break;
        }
    }
    static_cast<void>(std::fprintf(stderr,
                                   "ERROR %s: %s hasMessageId=%" PRIu32 " messageId=%" PRIu32
                                   " status=%" PRIu32 " nativeError=%" PRId32 "\n",
                                   cp_name, cp_description,
                                   static_cast<uint32_t>(c_error.hasMessageId),
                                   static_cast<uint32_t>(c_error.messageId),
                                   static_cast<uint32_t>(c_error.status), c_error.nativeError));
}

/// \~japanese
/// \brief 開始応答から3秒間、呼出しスレッドで受信と通知を行う。
/// \param driver 呼出し側が所有する計測中のDriver。
/// \return 取得期限まで計測を続けた場合はtrue、途中で計測状態を失った場合はfalse。
/// \~english
/// \brief Receive data and dispatch callbacks on the calling thread for three seconds after the start reply.
/// \param driver Caller-owned driver with measurement active.
/// \return True after measuring until the deadline, or false if measurement ends early.
/// \~
bool Acquire(Driver &driver)
{
    const std::chrono::steady_clock::time_point c_deadline =
        std::chrono::steady_clock::now() + std::chrono::seconds(3);
    while (std::chrono::steady_clock::now() < c_deadline) {
        const bool bc_isProcessed = driver.MeasuringData();
        if (!driver.IsMeasuring()) {
            return false;
        }
        // \~japanese 入力を処理できなければ、空回りを抑えるため取得期限を上限に10ms休む。
        // \~english If no input was processed, avoid spinning by sleeping for up to 10 ms within the deadline.
        if (!bc_isProcessed) {
            const std::chrono::steady_clock::time_point c_nextCheck =
                std::chrono::steady_clock::now() + std::chrono::milliseconds(10);
            std::this_thread::sleep_until(c_nextCheck < c_deadline ? c_nextCheck : c_deadline);
        }
    }
    return true;
}

/// \~japanese
/// \brief 固定の接続設定でUR01を1回実行し、停止結果を表示して通信資源を解放する。
/// \~english
/// \brief Run UR01 once with fixed connection settings, report the stop result and release the connection.
/// \~
void RunSample(void)
{
#if defined(UAM_SENSOR_SAMPLE_LOOPBACK_TEST) // UAM_SENSOR_SAMPLE_LOOPBACK_TEST
    // \~japanese 疑似センサと同じPCで動かすテスト用ビルドでは、ローカルポートを分ける。
    // \~english In the loopback test build, use a separate local port from the sensor emulator on the same host.
    const std::string c_sensorIp{"127.0.0.1"};
    const uint16_t c_localPort = 10941U;
#else  // UAM_SENSOR_SAMPLE_LOOPBACK_TEST
    const std::string c_sensorIp{"192.168.0.10"};
    const uint16_t c_localPort = 10940U;
#endif // UAM_SENSOR_SAMPLE_LOOPBACK_TEST
    const int32_t c_timeoutMs = 1000;
    Driver driver{};
    driver.SetSensorInformationCallback(PrintStatus);
    driver.SetDataCallback(PrintScan);
    driver.SetErrorCallback(PrintError);
    if (!driver.Open(c_sensorIp, c_localPort, c_timeoutMs)) {
        static_cast<void>(std::fputs("Open failed\n", stderr));
        PrintError(driver.GetLastErrorEvent());
        return;
    }

    static_cast<void>(std::fputs("START UR01\n", stderr));
    if (driver.Start(SCAN_MODE_T::DISTANCE_AND_LEVEL)) {
        if (Acquire(driver)) {
            static_cast<void>(std::fputs("STOP UR03\n", stderr));
            if (driver.Stop()) {
                static_cast<void>(std::puts("Stop confirmed"));
            } else {
                static_cast<void>(std::fputs("Stop not confirmed\n", stderr));
                PrintError(driver.GetLastErrorEvent());
            }
        } else {
            // \~japanese 受信途絶による自動停止などで計測状態を失うと、Stopは実行できない。
            // \~english Automatic stop on inactivity or another loss of measuring state prevents a Stop call.
            static_cast<void>(std::fputs("Acquisition interrupted; stop not confirmed\n", stderr));
        }
    } else {
        static_cast<void>(std::fputs("Start failed\n", stderr));
        PrintError(driver.GetLastErrorEvent());
    }

    // \~japanese 接続が開いていれば、Closeは別のUR03を送り、応答を待たずにソケットを解放する。
    // \~english If the connection is still open, Close sends a separate UR03 and releases the socket without waiting.
    if (!driver.Close()) {
        static_cast<void>(std::fputs("Close failed\n", stderr));
    }
}

} // namespace

/// \~japanese \brief 引数なしで接続サンプルを実行する。
/// \return 通信や表示の結果にかかわらず0。異常は標準エラー出力に表示する。
/// \~english \brief Run the connection sample without arguments.
/// \return Always zero. Report failures to standard error.
/// \~
int32_t main(void)
{
    try {
        RunSample();
    } catch (const std::exception &c_error) {
        static_cast<void>(std::fprintf(stderr, "Sample failed: %s\n", c_error.what()));
    }
    if (std::fflush(stdout) != 0 || std::ferror(stdout) != 0) {
        static_cast<void>(std::fputs("Console output failed\n", stderr));
    }
    return 0;
}
