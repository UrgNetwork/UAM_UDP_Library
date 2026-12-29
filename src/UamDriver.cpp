#include "Uam/UamDriver.h"
#include "internal/diagnostics/ConsoleError.h"
#include "internal/connection/UamUdpConnection.h"
#include <new>
#include <utility>

#undef max
namespace UamUdpLib
{

namespace Internal
{

/// \~japanese センサ操作用のDriverクラス。センサ一台につき1インスタンスを作成する。
/// \~english Driver for sensor operation. Create one instance per sensor. \~
class DriverImpl final
{
public:
    /// \~japanese \brief 状態を初期化する。
    /// \~english \brief Initialize state. \~
    DriverImpl(void);
    /// \~japanese \brief 解放前にCloseしてソケットを閉じる。
    /// \~english \brief Call Close() to close the socket before releasing resources. \~
    ~DriverImpl(void) noexcept;
    /// \~japanese \brief コピーを禁止する。 \~english \brief Prohibit copying. \~
    DriverImpl(const DriverImpl &c_other) = delete;
    /// \~japanese \brief コピー代入を禁止する。 \~english \brief Prohibit copy assignment. \~
    DriverImpl &operator=(const DriverImpl &c_other) = delete;
    /// \~japanese \brief ソケットを開く。
    /// \param c_sensorIpAddress センサIPv4文字列。
    /// \param c_localPort ローカルポート（1024〜65535）。
    /// \param c_receiveTimeoutMs 応答のタイムアウトと無通信の監視時間（ms）。0以下は無限待ち。
    /// \return 成功ならtrue。
    /// \~english \brief Open the socket.
    /// \param c_sensorIpAddress Sensor IPv4 address as text.
    /// \param c_localPort Local port (1024 to 65535).
    /// \param c_receiveTimeoutMs Reply and inactivity timeout in milliseconds.
    /// A value of zero or less selects indefinite waiting.
    /// \return True on success. \~
    bool Open(const std::string &c_sensorIpAddress = "192.168.0.10",
              uint16_t c_localPort = 10940U,
              int32_t c_receiveTimeoutMs = 1000);
    /// \~japanese \brief 計測を同期開始する。 \param c_mode UR00〜UR02。 \return 正常応答ならtrue。
    /// \~english \brief Start measurement synchronously. \param c_mode UR00 through UR02. \return True on accepted reply. \~
    bool Start(SCAN_MODE_T c_mode);
    /// \~japanese \brief UR03を送信し、計測を停止する。 \return 正常な応答を受信すればtrue。
    /// \~english \brief Send UR03 to stop measurement. \return True if a successful reply is received. \~
    bool Stop(void);
    /// \~japanese \brief 資源を回収する。 \return 回収できればtrue。
    /// \details 開いていればUR03を1回送り、応答を待たずに閉じる。送信失敗時も資源を解放する。
    /// \~english \brief Release resources. \return True if the resources were released.
    /// \details If open, send UR03 once and close without waiting for a reply. Release resources even if sending fails. \~
    bool Close(void);
    /// \~japanese \brief ソケットが開いているかどうかを返す。
    /// \~english \brief Return whether the socket is open. \~
    bool IsOpened(void) const noexcept;
    /// \~japanese \brief 計測状態かを返す。 \~english \brief Return whether measuring. \~
    bool IsMeasuring(void) const noexcept;
    /// \~japanese \brief 現在の計測モードを返す。 \~english \brief Return the current scan mode. \~
    SCAN_MODE_T GetCurrentScanMode(void) const noexcept;
    /// \~japanese \brief 最新エラーをコピーする。未記録なら初期値を返す。
    /// \~english \brief Copy the latest error. Return the initial value if no error has been recorded. \~
    ERROR_EVENT_T GetLastErrorEvent(void) const noexcept;
    /// \~japanese \brief 状態通知を登録する。 \param callback 計測中の変更は受け付けない。
    /// \~english \brief Register the status callback. \param callback Changes are rejected during measurement. \~
    void SetOperationStatusCallback(SENSOR_INFORMATION_CALLBACK_T callback);
    /// \~japanese \brief 計測通知を登録する。 \param callback 計測中の変更は受け付けない。
    /// \~english \brief Register the scan callback. \param callback Changes are rejected during measurement. \~
    void SetDataCallback(DATA_CALLBACK_T callback);
    /// \~japanese \brief エラー通知を登録する。 \param callback 計測中の変更は受け付けない。
    /// \~english \brief Register the error callback. \param callback Changes are rejected during measurement. \~
    void SetErrorCallback(ERROR_CALLBACK_T callback);

    /// \~japanese
    /// \brief 連続取得中のデータ取得用メソッド
    /// \return データ取得に成功した場合はtrueを返す。失敗した場合はfalseを返す。
    /// \details Start()で計測を開始した後に、定期的に呼び出すことで、データ取得が可能。取得頻度は、センサの計測周期（30ms）よりも短い周期で呼び出す必要がある。
    /// \~english
    /// \brief Acquire data during continuous measurement.
    /// \return True if data acquisition succeeds. False if it fails.
    /// \details After starting measurement with Start(), call this method periodically to acquire data.
    /// Use a polling interval shorter than the sensor's 30 ms measurement cycle.
    /// \~
    bool MeasuringData(void);

private:
    /// \~japanese \brief 要求を1回送り、OPENで設定した期限まで応答を待つ。応答受信タイムアウトは1000ms固定。
    /// \param c_commandNumber UR番号0～3。 \return 正常な対応応答ならtrue。
    /// \~english \brief Send a request once and wait until the configured absolute deadline; a negative timeout waits indefinitely.
    /// \param c_commandNumber UR number zero through three. \return True for a matching successful reply. \~
    bool ExecuteCommand(uint8_t c_commandNumber);
    /// \~japanese \brief 解析結果をコールバックへ通知する。 \param c_event 今回の処理結果。
    /// \~english \brief Notify the callback of the parsed results. \param c_event Current processing result. \~
    void DispatchCallback(const CONNECTION_EVENT_T &c_event);
    /// \~japanese \brief API失敗を記録する。コールバック通知はしない。 \param c_category 分類。 \param c_nativeError OS番号、なければ0。
    /// \~english \brief Record API failure without notification. \param c_category Category. \param c_nativeError OS code, or zero. \~
    void RecordFailure(ERROR_CATEGORY_T c_category, int32_t c_nativeError = 0) noexcept;
    /// \~japanese \brief 待機時間が無限かどうかを返す。 \~english \brief Return whether the wait time is infinite. \~
    bool IsInfiniteWait(void) const;
    UamUdpConnection m_connection;
    DRIVER_STATE_T m_state;
    SCAN_MODE_T m_scanMode;
    ERROR_EVENT_T m_lastError;
    SENSOR_INFORMATION_CALLBACK_T m_statusCallback;
    SCAN_DATA_CALLBACK_T m_dataCallback;
    ERROR_CALLBACK_T m_errorCallback;
    /// \~japanese コールバックの再入で受信領域が上書きされないように、アクティブな呼出しをマークする。
    /// \~english Mark an active call to prevent callback reentry from overwriting receive storage. \~
    bool m_isProcessing;
    int32_t m_receiveTimeoutMs;
    std::chrono::steady_clock::time_point m_receiveDeadline;
};

DriverImpl::DriverImpl(void)
    : m_connection()
    , m_state(DRIVER_STATE_T::CLOSED)
    , m_scanMode(SCAN_MODE_T::DISTANCE)
    , m_lastError{}
    , m_statusCallback()
    , m_dataCallback()
    , m_errorCallback()
    , m_isProcessing(false)
    , m_receiveTimeoutMs(1000)
    , m_receiveDeadline(std::chrono::steady_clock::time_point::max())
{}

DriverImpl::~DriverImpl(void) noexcept
{
    static_cast<void>(Close());
}

bool DriverImpl::Open(const std::string &c_sensorIpAddress,
                      const uint16_t c_localPort,
                      const int32_t c_receiveTimeoutMs)
{
    if (m_state != DRIVER_STATE_T::CLOSED) {
        // \~japanese CLOSED以外の状態でOpenは失敗する。 \~english Open fails when not CLOSED. \~
        RecordFailure(ERROR_CATEGORY_T::INVALID_STATE);
        return false;
    }
    if (c_sensorIpAddress.empty() || c_sensorIpAddress.find('\0') != std::string::npos ||
        c_localPort < 1024U) {
        RecordFailure(ERROR_CATEGORY_T::INVALID_ARGUMENT);
        return false;
    }
    const SOCKET_OPEN_RESULT_T c_result = m_connection.Open(c_sensorIpAddress.c_str(), c_localPort);
    if (c_result != SOCKET_OPEN_RESULT_T::SUCCESS) {
        RecordFailure(c_result == SOCKET_OPEN_RESULT_T::INVALID_ARGUMENT
                          ? ERROR_CATEGORY_T::INVALID_ARGUMENT
                          : ERROR_CATEGORY_T::OPERATION_FAILURE);
        return false;
    }
    m_receiveTimeoutMs = c_receiveTimeoutMs;
    m_state = DRIVER_STATE_T::OPENED;
    m_lastError = ERROR_EVENT_T{};
    return true;
}

bool DriverImpl::Start(const SCAN_MODE_T c_mode)
{
    if (m_state == DRIVER_STATE_T::CLOSED) {
        RecordFailure(ERROR_CATEGORY_T::INVALID_STATE);
        return false;
    }
    // \~japanese 計測開始前に解析済みデータを消す。 \~english Clear parsed data before starting measurement. \~
    m_connection.Reset();

    if (ExecuteCommand(static_cast<uint8_t>(c_mode))) {
        m_state = DRIVER_STATE_T::MEASURING;
        m_scanMode = c_mode;
        m_receiveDeadline =
            std::chrono::steady_clock::now() + std::chrono::milliseconds(m_receiveTimeoutMs);
        return true;
    }
    return false;
}

bool DriverImpl::Stop(void)
{
    if (m_state != DRIVER_STATE_T::MEASURING) {
        RecordFailure(ERROR_CATEGORY_T::INVALID_STATE);
        return false;
    }
    // \~japanese 停止待ちの間は通知しない。失敗した場合は計測状態を保持し、保存済みの解析データを捨てる。
    // \~english Suppress notifications during stopping; on failure retain measurement state and discard retained parsed data.
    m_connection.Reset();
    if (!ExecuteCommand(03U)) {
        return false;
    }
    m_state = DRIVER_STATE_T::OPENED;
    m_receiveDeadline = std::chrono::steady_clock::time_point::max();
    return true;
}

bool DriverImpl::Close(void)
{
    if (m_state == DRIVER_STATE_T::CLOSED) {
        // \~japanese 既に閉じている。 \~english Already closed. \~
        return true;
    }
    if (m_connection.IsOpen()) {
        // \~japanese UR03を送信して応答を待たずに閉じる。 \~english Send UR03 and close without waiting for a reply. \~
        m_connection.SendCommand(3U);
        if (!m_connection.Close()) {
            return false;
        }
    }
    m_state = DRIVER_STATE_T::CLOSED;
    m_receiveDeadline = std::chrono::steady_clock::time_point::max();
    return true;
}

bool DriverImpl::IsOpened(void) const noexcept
{
    return m_state != DRIVER_STATE_T::CLOSED;
}

bool DriverImpl::IsMeasuring(void) const noexcept
{
    return m_state == DRIVER_STATE_T::MEASURING;
}

SCAN_MODE_T DriverImpl::GetCurrentScanMode(void) const noexcept
{
    return m_scanMode;
}

ERROR_EVENT_T DriverImpl::GetLastErrorEvent(void) const noexcept
{
    return m_lastError;
}

void DriverImpl::SetOperationStatusCallback(SENSOR_INFORMATION_CALLBACK_T callback)
{
    if (!IsMeasuring()) {
        m_statusCallback.swap(callback);
    } else {
        WriteConsoleError("Driver: status callback change rejected while measuring\n");
    }
}

void DriverImpl::SetDataCallback(DATA_CALLBACK_T callback)
{
    if (!IsMeasuring()) {
        m_dataCallback.swap(callback);
    } else {
        WriteConsoleError("Driver: data callback change rejected while measuring\n");
    }
}

void DriverImpl::SetErrorCallback(ERROR_CALLBACK_T callback)
{
    if (!IsMeasuring()) {
        m_errorCallback.swap(callback);
    } else {
        WriteConsoleError("Driver: error callback change rejected while measuring\n");
    }
}

bool DriverImpl::MeasuringData(void)
{
    if (m_isProcessing) {
        // \~japanese コールバックからの再入禁止。 \~english Calls from within a callback are rejected. \~
        RecordFailure(ERROR_CATEGORY_T ::OPERATION_FAILURE);
        return false;
    }
    m_isProcessing = true;
    if (m_state != DRIVER_STATE_T::MEASURING) {
        RecordFailure(ERROR_CATEGORY_T::INVALID_STATE);
        m_isProcessing = false;
        return false;
    }
    CONNECTION_EVENT_T event{};
    const uint8_t c_activeCommand = static_cast<uint8_t>(m_scanMode);
    m_connection.MeasuringData(c_activeCommand, event, [this](const CONNECTION_EVENT_T &c_event) {
        DispatchCallback(c_event);
    });
    // \~japanese タイムアウトのチェックは、受信パケットがなくても行う。
    // \~english Check the timeout even when no packet is received.
    if (!IsInfiniteWait() && std::chrono::steady_clock::now() >= m_receiveDeadline) {
        event = CONNECTION_EVENT_T{};
        event.kind = CONNECTION_EVENT_KIND_T::FAILURE;
        event.error.category = ERROR_CATEGORY_T::TIMEOUT;
        m_receiveDeadline = std::chrono::steady_clock::time_point::max();
        m_connection.Reset();
        SOCKET_IO_RESULT_T c_sent = m_connection.SendCommand(3U);
        if (c_sent.m_status != SOCKET_IO_STATUS_T::SUCCESS || c_sent.m_size != 14U) {
            event.error.category = c_sent.m_nativeError == 0 ? ERROR_CATEGORY_T::SOCKET_FAILURE
                                                             : ERROR_CATEGORY_T::OS_API_FAILURE;
            event.error.nativeError = c_sent.m_nativeError;
            m_connection.Close();
            m_state = DRIVER_STATE_T::CLOSED;
            m_scanMode = SCAN_MODE_T::DISTANCE;
            DispatchCallback(event);
            m_isProcessing = false;
            return false;
        }
        DispatchCallback(event);
        // \~japanese 自動停止の応答は待たずOPENEDへ戻す。受信再開には明示的なStartが必要。
        // \~english Return to OPENED without waiting for the automatic-stop reply. Reception requires an explicit Start.
        m_state = DRIVER_STATE_T::OPENED;
    }
    m_isProcessing = false;
    return event.kind == CONNECTION_EVENT_KIND_T::FRAGMENT ||
           event.kind == CONNECTION_EVENT_KIND_T::REPLY ||
           event.kind == CONNECTION_EVENT_KIND_T::STATUS ||
           event.kind == CONNECTION_EVENT_KIND_T::SCAN_COMPLETED;
}

bool DriverImpl::ExecuteCommand(const uint8_t c_commandNumber)
{
    // \~japanese UR00〜UR03を送信し、応答を待つ。 \~english Send UR00 through UR03 and wait for a reply. \~
    const std::chrono::steady_clock::time_point c_deadline =
        std::chrono::steady_clock::now() + std::chrono::milliseconds(1000);
    const SOCKET_IO_RESULT_T c_sent = m_connection.SendCommand(c_commandNumber);
    if (c_sent.m_status != SOCKET_IO_STATUS_T::SUCCESS || c_sent.m_size != 14U) {
        // \~japanese 送信失敗。 \~english Send failure. \~
        RecordFailure(c_sent.m_nativeError == 0 ? ERROR_CATEGORY_T::SOCKET_FAILURE
                                                : ERROR_CATEGORY_T::OS_API_FAILURE,
                      c_sent.m_nativeError);
        return false;
    }
    while (std::chrono::steady_clock::now() < c_deadline) {
        CONNECTION_EVENT_T event{};
        m_connection.ReceiveResponse(c_commandNumber, event);
        if (event.kind == CONNECTION_EVENT_KIND_T::REPLY &&
            event.commandNumber == c_commandNumber) {
            return true;
        }
        if (event.kind == CONNECTION_EVENT_KIND_T::FAILURE) {
            m_lastError = event.error;
            if (!m_connection.IsOpen()) {
                // \~japanese ソケットが閉じられた。 \~english Connection closed. \~
                m_state = DRIVER_STATE_T::CLOSED;
                m_scanMode = SCAN_MODE_T::DISTANCE;
                return false;
            }
            if (event.packetSize == 16U && event.commandNumber == c_commandNumber) {
                return false;
            }
        }
        if (event.kind == CONNECTION_EVENT_KIND_T::FRAGMENT ||
            event.kind == CONNECTION_EVENT_KIND_T::STATUS ||
            event.kind == CONNECTION_EVENT_KIND_T::SCAN_COMPLETED) {
            continue;
        }

        // \~japanese 受信パケットがなく、期限切れもない場合は、期限まで待つ。 \~english When no packet is received and no expiration occurs, wait until the deadline. \~
        const std::chrono::steady_clock::time_point c_now = std::chrono::steady_clock::now();
        if (c_now >= c_deadline) {
            // \~japanese 期限切れ。 \~english Expired. \~
            RecordFailure(ERROR_CATEGORY_T::TIMEOUT);
            return false;
        }
        const std::chrono::steady_clock::duration c_remaining = c_deadline - c_now;
        std::chrono::milliseconds waitDuration =
            std::chrono::duration_cast<std::chrono::milliseconds>(c_remaining);
        if (waitDuration < c_remaining) {
            ++waitDuration;
        }

        const int32_t c_remainingMs = static_cast<int32_t>(waitDuration.count());
        if (c_remainingMs > 0) {
            const SOCKET_IO_RESULT_T c_waited = m_connection.WaitReadable(c_remainingMs);
            if (c_waited.m_status != SOCKET_IO_STATUS_T::SUCCESS &&
                c_waited.m_status != SOCKET_IO_STATUS_T::WAIT_EXPIRED) {
                // \~japanese 待機失敗。 \~english Wait failure. \~
                RecordFailure(c_waited.m_nativeError == 0 ? ERROR_CATEGORY_T::SOCKET_FAILURE
                                                          : ERROR_CATEGORY_T::OS_API_FAILURE,
                              c_waited.m_nativeError);
                return false;
            }
        }
    }
    RecordFailure(ERROR_CATEGORY_T::TIMEOUT);
    return false;
}

void DriverImpl::DispatchCallback(const CONNECTION_EVENT_T &c_event)
{
    if ((c_event.kind == CONNECTION_EVENT_KIND_T::STATUS ||
         c_event.kind == CONNECTION_EVENT_KIND_T::SCAN_COMPLETED ||
         c_event.kind == CONNECTION_EVENT_KIND_T::FRAGMENT)) {
        // \~japanese 受信パケットを処理した場合は、期限を更新する。
        // \~english When a received packet is processed, update the deadline.
        m_receiveDeadline =
            std::chrono::steady_clock::now() + std::chrono::milliseconds(m_receiveTimeoutMs);
    }
    if (c_event.kind == CONNECTION_EVENT_KIND_T::STATUS && IsMeasuring() && m_statusCallback) {
        m_statusCallback(c_event.sensorData);
    } else if (c_event.kind == CONNECTION_EVENT_KIND_T::SCAN_COMPLETED && IsMeasuring() &&
               m_dataCallback) {
        const auto c_latestScan = m_connection.GetLatestScan();
        if (!c_latestScan.distances.empty()) {
            m_dataCallback(c_latestScan);
        }
    } else if (c_event.kind == CONNECTION_EVENT_KIND_T::FAILURE) {
        if (!m_connection.IsOpen()) {
            m_state = DRIVER_STATE_T::CLOSED;
            m_scanMode = SCAN_MODE_T::DISTANCE;
            m_receiveDeadline = std::chrono::steady_clock::time_point::max();
        }
        m_lastError = c_event.error;
        if (m_errorCallback) {
            m_errorCallback(c_event.error);
        }
    } else {
        // \~japanese 受理応答と未完成分割には利用者向け通知がない。
        // \~english Acceptance replies and incomplete fragments have no user notification.
        return;
    }
}

void DriverImpl::RecordFailure(const ERROR_CATEGORY_T c_category,
                               const int32_t c_nativeError) noexcept
{
    m_lastError = {c_category, 0U, false, 0U, c_nativeError};
}

bool DriverImpl::IsInfiniteWait(void) const
{
    return m_receiveTimeoutMs <= 0;
}
} // namespace Internal

Driver::Driver(void) noexcept
    : mp_impl(nullptr)
{
    mp_impl.reset(new (std::nothrow) Internal::DriverImpl());
}

Driver::~Driver(void) noexcept = default;

bool Driver::Open(const std::string &c_sensorIpAddress,
                  const uint16_t c_localPort,
                  const int32_t c_receiveTimeoutMs)
{
    return mp_impl != nullptr && mp_impl->Open(c_sensorIpAddress, c_localPort, c_receiveTimeoutMs);
}

bool Driver::Start(const SCAN_MODE_T c_mode)
{
    return mp_impl != nullptr && mp_impl->Start(c_mode);
}

bool Driver::Stop(void)
{
    return mp_impl != nullptr && mp_impl->Stop();
}

bool Driver::Close(void)
{
    return mp_impl == nullptr || mp_impl->Close();
}

bool Driver::IsOpened(void) const noexcept
{
    return mp_impl != nullptr && mp_impl->IsOpened();
}

bool Driver::IsMeasuring(void) const noexcept
{
    return mp_impl != nullptr && mp_impl->IsMeasuring();
}

SCAN_MODE_T Driver::GetCurrentScanMode(void) const noexcept
{
    return mp_impl != nullptr ? mp_impl->GetCurrentScanMode() : SCAN_MODE_T::DISTANCE;
}

ERROR_EVENT_T Driver::GetLastErrorEvent(void) const noexcept
{
    if (mp_impl == nullptr) {
        return {ERROR_CATEGORY_T::OPERATION_FAILURE, 0U, false, 0U, 0};
    }
    return mp_impl->GetLastErrorEvent();
}

void Driver::SetSensorInformationCallback(SENSOR_INFORMATION_CALLBACK_T callback)
{
    if (mp_impl != nullptr) {
        mp_impl->SetOperationStatusCallback(std::move(callback));
    }
}

void Driver::SetDataCallback(DATA_CALLBACK_T callback)
{
    if (mp_impl != nullptr) {
        mp_impl->SetDataCallback(std::move(callback));
    }
}

void Driver::SetErrorCallback(ERROR_CALLBACK_T callback)
{
    if (mp_impl != nullptr) {
        mp_impl->SetErrorCallback(std::move(callback));
    }
}

bool Driver::MeasuringData(void)
{
    return mp_impl != nullptr && mp_impl->MeasuringData();
}

} // namespace UamUdpLib
