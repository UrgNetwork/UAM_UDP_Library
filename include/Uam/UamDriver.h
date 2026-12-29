/// \file
/// \~japanese \brief UAMセンサのUDP通信と計測に使うAPI。
/// \~english \brief UDP communication and measurement API for UAM sensors. \~
#ifndef UAM_UDP_LIBRARY_INCLUDE_UAM_UAM_DRIVER_H // UAM_UDP_LIBRARY_INCLUDE_UAM_UAM_DRIVER_H
#define UAM_UDP_LIBRARY_INCLUDE_UAM_UAM_DRIVER_H

#include <stdint.h>
#include <stdbool.h>
#include <memory>
#include <functional>
#include <string>
#include <vector>

namespace UamUdpLib
{

namespace Internal
{
class DriverImpl;
}

/// \~japanese ドライバの接続・計測状態。
/// \~english Driver connection and measurement state. \~
enum class DRIVER_STATE_T : uint8_t { CLOSED, OPENED, MEASURING };
/// \~japanese 計測モード。 \~english Measurement mode. \~
enum class SCAN_MODE_T : uint8_t {
    DISTANCE = 0U,
    DISTANCE_AND_LEVEL = 1U,
    HIGH_RESOLUTION_DISTANCE = 2U
};
/// \~japanese エラーの分類。 \~english Error category. \~
enum class ERROR_CATEGORY_T : uint8_t {
    NONE,
    SEQUENCE_ERROR,
    CRC_ERROR,
    HEADER_ERROR,
    SENSOR_STATUS_ERROR,
    TIMEOUT,
    DUPLICATE_PACKET,
    /// \~japanese OSエラー番号を伴わない通信エラー。
    /// \~english Communication error without an OS error code. \~
    SOCKET_FAILURE,
    INVALID_ARGUMENT,
    INVALID_STATE,
    OPERATION_FAILURE,
    /// \~japanese OSエラー番号を伴う通信エラー。番号はnativeErrorで確認できる。
    /// \~english Communication error with an OS error code in nativeError. \~
    OS_API_FAILURE
};

/// \~japanese センサが通知する動作状態。
/// \~english Operating status reported by the sensor. \~
struct OPERATION_STATUS_PARAMS_T {
    /// \~japanese 動作モードの生値。 \~english Raw operating mode. \~
    uint8_t operatingMode;
    /// \~japanese 選択中のエリア番号（1～256）。
    /// \~english Selected area number (1 to 256). \~
    uint16_t areaNumber;
    /// \~japanese センサがエラー状態かどうか (0: エラーなし, 1: エラーあり)。
    /// \~english Sensor error status (0: no error, 1: error). \~
    uint16_t errorStatus;
    /// \~japanese エラー値。生値に0x40を加算した7セグ表示用の値を保持する \~english Error value for a seven-segment display, calculated by adding 0x40 to the raw value. \~
    uint16_t lastErrorNumber;
    /// \~japanese ロックアウト状態の生値。 \~english Raw lockout state. \~
    uint8_t lockoutStatus;
    /// \~japanese OSSD1の状態。 \~english OSSD1 state. \~
    uint8_t ossd1Status;
    /// \~japanese OSSD2の状態。 \~english OSSD2 state. \~
    uint8_t ossd2Status;
    /// \~japanese 警告1の状態。 \~english Warning 1 state. \~
    uint8_t warning1Status;
    /// \~japanese 警告2の状態。 \~english Warning 2 state. \~
    uint8_t warning2Status;
    /// \~japanese OSSD3の状態。 \~english OSSD3 state. \~
    uint8_t ossd3Status;
    /// \~japanese OSSD4の状態。 \~english OSSD4 state. \~
    uint8_t ossd4Status;
    /// \~japanese 保護領域1のミューティングとオーバーライドの状態。
    /// \~english Muting and override state for protection zone 1. \~
    uint8_t mutingOverrideStateProtectionZone1;
    /// \~japanese 保護領域2のミューティングとオーバーライドの状態。
    /// \~english Muting and override state for protection zone 2. \~
    uint8_t mutingOverrideStateProtectionZone2;
    /// \~japanese 保護領域1のリセット要求。 \~english Reset request for protection zone 1. \~
    uint8_t resetRequestProtectionZone1;
    /// \~japanese 保護領域2のリセット要求。 \~english Reset request for protection zone 2. \~
    uint8_t resetRequestProtectionZone2;
    /// \~japanese エンコーダ速度の生値。 \~english Raw encoder velocity. \~
    uint16_t encoderVelocity;
    /// \~japanese センサが記録した時刻の生値。
    /// \~english Raw timestamp recorded by the sensor. \~
    uint32_t timestamp;
    /// \~japanese スタンバイ状態の生値。 \~english Raw standby state. \~
    uint8_t standbyStatus;
    /// \~japanese 汚れ警告の生値。 \~english Raw contamination warning. \~
    uint8_t contaminationWarning;
    /// \~japanese エンコーダ入力パターン番号。 \~english Encoder input pattern number. \~
    uint8_t encoderInputPatternNumber;
    /// \~japanese エンコーダ角速度の生値。 \~english Raw encoder angular velocity. \~
    uint16_t encoderAngleVelocity;
};

/// \~japanese 1スキャン分の計測値。距離とレベルはセンサの生値。
/// \~english Measurements for one complete scan. Distances and levels are raw sensor values. \~
struct SCAN_DATA_T {
    std::vector<uint16_t> distances;
    /// \~japanese 各測定点のレベル値。DISTANCE_AND_LEVEL以外では空。
    /// \~english Level at each measurement point. Empty in modes other than DISTANCE_AND_LEVEL. \~
    std::vector<uint16_t> levels;
    SCAN_MODE_T scanMode;
    uint16_t messageId;
};

/// \~japanese エラー1件の情報。 \~english Information about one error. \~
struct ERROR_EVENT_T {
    ERROR_CATEGORY_T category;
    /// \~japanese センサが応答で返したステータスコード。
    /// \~english Status code from the sensor reply. \~
    uint8_t status;
    /// \~japanese このエラーのmessageIdが有効ならtrue。
    /// \~english True if messageId is valid for this error. \~
    bool hasMessageId;
    uint16_t messageId;
    /// \~japanese OSエラー番号。該当する番号がない場合は0。
    /// \~english OS error code, or zero if none is available. \~
    int32_t nativeError;
};

/// \~japanese センサの動作状態を受け取るコールバック。
/// \~english Callback for sensor operating status. \~
using SENSOR_INFORMATION_CALLBACK_T = std::function<void(const OPERATION_STATUS_PARAMS_T &)>;
using SCAN_DATA_CALLBACK_T = std::function<void(const SCAN_DATA_T &)>;
using DATA_CALLBACK_T = SCAN_DATA_CALLBACK_T;
using ERROR_CALLBACK_T = std::function<void(const ERROR_EVENT_T &)>;

/// \~japanese \brief センサ1台と通信し、計測を開始・停止する。
/// \details コールバックで受け取ったデータを後で使う場合は、コールバックから戻る前にコピーする。
/// コールバックが参照するオブジェクトは、登録を解除するまで有効に保つ。
/// \~english \brief Communicate with one sensor and start or stop measurement.
/// \details If you need callback data later, copy it before the callback returns.
/// Keep objects referenced by a callback alive until it is unregistered. \~
class Driver final
{
public:
    /// \~japanese \brief 未接続のドライバを作成する。
    /// \~english \brief Create a disconnected driver. \~
    Driver(void) noexcept;
    /// \~japanese \brief 接続を閉じる。コールバック内でドライバを破棄しないこと。
    /// \~english \brief Close the connection. Do not destroy the driver from a callback. \~
    ~Driver(void) noexcept;
    /// \~japanese \brief ドライバはコピーできない。 \~english \brief The driver cannot be copied. \~
    Driver(const Driver &c_other) = delete;
    /// \~japanese \brief ドライバはムーブ代入できない。
    /// \~english \brief Move assignment is disabled. \~
    Driver &operator=(Driver &&other) = delete;
    /// \~japanese \brief センサとのUDP通信を開始する。未接続時に呼ぶ。
    /// \param c_sensorIpAddress センサのIPv4アドレス。
    /// \param c_localPort 受信に使うローカルUDPポート（1024～65535）。
    /// \param c_receiveTimeoutMs 応答のタイムアウトと無通信の監視時間（ms）。0以下は無限待ち。無限待ちでない場合、センサのデータ取得間隔（30ms）よりも大きい値にする必要がある。
    /// \return 接続を開いた場合はtrue。falseの場合はGetLastErrorEventで失敗の分類を確認できる。
    /// \details 宛先IPv4の変換失敗、先頭バイトが0または224～の宛先はINVALID_ARGUMENT。
    /// \~english \brief Open a UDP connection to the sensor. Call only when disconnected.
    /// \param c_sensorIpAddress Sensor IPv4 address.
    /// \param c_localPort Local UDP receive port (1024 to 65535).
    /// \param c_receiveTimeoutMs Reply timeout and inactivity monitoring interval in milliseconds.
    /// With a value of zero or less, the driver waits indefinitely for replies and disables inactivity monitoring.
    /// A finite timeout must exceed the sensor's 30 ms data acquisition interval.
    /// \return True if the connection was opened. On false, GetLastErrorEvent reports the failure category.
    /// \details Destination IPv4 conversion failure or a first byte of 0 or 224 through 255 yields INVALID_ARGUMENT.
    /// \~
    bool Open(const std::string &c_sensorIpAddress = "192.168.0.10",
              uint16_t c_localPort = 10940U,
              int32_t c_receiveTimeoutMs = 1000U);
    /// \~japanese \brief 接続中のセンサに計測開始を指示し、応答を待つ。
    /// \param c_mode 計測モード。
    /// \return センサが開始要求を受理した場合はtrue。
    /// \~english \brief Send a start request to the connected sensor and wait for its reply.
    /// \param c_mode Measurement mode.
    /// \return True if the sensor accepted the start request. \~
    bool Start(SCAN_MODE_T c_mode);
    /// \~japanese \brief 計測中のセンサに停止を要求し、応答を待つ。
    /// \return センサが停止要求を受理した場合はtrue。
    /// \~english \brief Request a stop during measurement and wait for the reply.
    /// \return True if the sensor accepted the stop request. \~
    bool Stop(void);
    /// \~japanese \brief 接続が開いていれば停止を要求し、応答を待たずに閉じる。
    /// \return 接続を閉じた場合、またはすでに閉じていた場合はtrue。
    /// \details 計測時はStopで計測を停止してから、Closeでポートを閉じることを推奨する。
    /// \~english \brief If the connection is open, request a stop and close without waiting for a reply.
    /// \return True if the connection was closed or was already closed.
    /// \details During measurement, the recommended sequence is to call Stop() and then close the port with Close().
    /// \~
    bool Close(void);
    /// \~japanese \brief センサとの接続が開いているかを調べる。
    /// \return 接続中はtrue。計測中もtrueを返す。
    /// \~english \brief Check whether the connection to the sensor is open.
    /// \return True if the connection is open, including during measurement. \~
    bool IsOpened(void) const noexcept;
    /// \~japanese \brief 計測中ならtrueを返す。
    /// \~english \brief Return true while measuring. \~
    bool IsMeasuring(void) const noexcept;
    /// \~japanese \brief 現在設定されている計測モードを返す。
    /// \~english \brief Return the current measurement mode setting. \~
    SCAN_MODE_T GetCurrentScanMode(void) const noexcept;
    /// \~japanese \brief 最新のエラー情報のコピーを返す。エラーの記録がない場合、categoryはNONE。
    /// \~english \brief Return a copy of the latest error. Its category is NONE if no error is recorded. \~
    ERROR_EVENT_T GetLastErrorEvent(void) const noexcept;
    /// \~japanese \brief センサの動作状態を受信したときに呼ぶ関数を登録する。計測中は変更できない。
    /// \param callback 登録する関数。空のコールバックを渡すと登録を解除する。
    /// \~english \brief Register a callback for when sensor operating status is received. It cannot be changed while measuring.
    /// \param callback Function to call. Pass an empty callback to unregister it. \~
    void SetSensorInformationCallback(SENSOR_INFORMATION_CALLBACK_T callback);
    /// \~japanese \brief 1スキャン分の計測値がそろったときに呼ぶ関数を登録する。計測中は変更できない。
    /// \param callback 登録する関数。空のコールバックを渡すと登録を解除する。
    /// \~english \brief Set the callback for each completed scan. It cannot be changed while measuring.
    /// \param callback Function to call. Pass an empty callback to unregister it. \~
    void SetDataCallback(DATA_CALLBACK_T callback);
    /// \~japanese \brief 受信処理でエラーが起きたときに呼ぶ関数を登録する。計測中は変更できない。
    /// \param callback 登録する関数。空のコールバックを渡すと登録を解除する。
    /// \~english \brief Set the callback for receive errors. It cannot be changed while measuring.
    /// \param callback Function to call. Pass an empty callback to unregister it. \~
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
    std::unique_ptr<Internal::DriverImpl> mp_impl;
};

} // namespace UamUdpLib
#endif // UAM_UDP_LIBRARY_INCLUDE_UAM_UAM_DRIVER_H
