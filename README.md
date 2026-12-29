# UAM UDP Communication Library

[日本語](#日本語) · [English](#english)

## 日本語

Windows / Linux で UAM センサと UDP 通信し、距離・レベル・センサの動作状態を取得する C++ ライブラリです。C++ の最低保証バージョンは **C++11** です。

### サンプルを動かす

CMake 3.20 以上と C++11 以降に対応したコンパイラを用意してください。
[サンプル](examples/UamSensorSample.cpp)は実機に接続し、UR01 で距離とレベルを 3 秒間表示してから計測を停止します。

1. PC とセンサが通信できることを確認します。
2. サンプルの `RunSample()` で、センサの IPv4 アドレス `c_sensorIp`（既定値 `192.168.0.10`）と PC の受信ポート `c_localPort`（既定値 `10940`）を環境に合わせます。
3. リポジトリのルートでビルドし、下表のコマンドで実行します。

```sh
cmake -S . -B build-sample
cmake --build build-sample --config Release
```

| 環境 | 実行コマンド |
| --- | --- |
| Windows（Visual Studio / PowerShell） | `.\build-sample\Release\UamSensorSample.exe` |
| Linux（Make / Ninja） | `./build-sample/UamSensorSample` |

### アプリケーションに組み込む

アプリのターゲット名が `MyApp` で、このリポジトリを `UAM_UDP_Library` に置いた場合は、`CMakeLists.txt` の `MyApp` 定義後に次の 2 行を追加します。

```cmake
add_subdirectory(UAM_UDP_Library)
target_link_libraries(MyApp PRIVATE UamUdpTransport)
```

公開ヘッダ [`Uam/UamDriver.h`](include/Uam/UamDriver.h) をインクルードします。センサ 1 台につき `UamUdpLib::Driver` を 1 個作り、同じスレッドから順番に呼び出します。

1. `SetDataCallback()` で完成したスキャンの受け取り先を登録します。状態は `SetSensorInformationCallback()`、受信エラーは `SetErrorCallback()` で受け取れます。
2. `Open(sensorIp, localPort, timeoutMs)` で通信を開始し、`Start(mode)` で計測を開始します。
3. 計測中は **30 ms より短い間隔で** `MeasuringData()` を呼びます。受信待ちはせず、データがない場合も `false` を返します。
4. 計測を終了するときは `Stop()` で停止要求（UR03）への応答を確認し、`Close()` でソケットを閉じます。

| 計測モード（`UamUdpLib::SCAN_MODE_T`） | コマンド | 取得データ |
| --- | --- | --- |
| `DISTANCE` | UR00 | 距離 |
| `DISTANCE_AND_LEVEL` | UR01 | 距離とレベル |
| `HIGH_RESOLUTION_DISTANCE` | UR02 | 高分解能の距離 |

コールバックは `MeasuringData()` の呼び出し中に実行されます。距離とレベルはセンサの生値です。後で使うデータはコールバック内でコピーしてください。

`Start()` と `Stop()` の応答期限は **1000 ms** で固定です。`Open()` の第 3 引数は計測中の無通信監視時間です。既定値は 1000 ms で、0 以下を指定すると監視を無効にできます。

操作に失敗した場合は `GetLastErrorEvent()` で直近のエラーを確認してください。

## English

This C++ library reads distances, signal levels, and operating status from UAM sensors over UDP on Windows and Linux. The minimum supported C++ standard is **C++11**.

### Run the sample

You need CMake 3.20 or later and a compiler that supports C++11 or later.
The [sample](examples/UamSensorSample.cpp) connects to a physical sensor, displays distances and levels for three seconds using UR01, then stops measurement.

1. Check that your PC can reach the sensor.
2. In the sample’s `RunSample()`, set `c_sensorIp` to the sensor’s IPv4 address (default `192.168.0.10`) and `c_localPort` to the PC’s UDP receive port (default `10940`).
3. Build from the repository root, then run the command for your platform.

```sh
cmake -S . -B build-sample
cmake --build build-sample --config Release
```

| Platform | Run command |
| --- | --- |
| Windows (Visual Studio / PowerShell) | `.\build-sample\Release\UamSensorSample.exe` |
| Linux (Make / Ninja) | `./build-sample/UamSensorSample` |

### Use the library in your application

If your application target is `MyApp` and this repository is in the `UAM_UDP_Library` subdirectory, add these lines to your application's `CMakeLists.txt` after defining `MyApp`.

```cmake
add_subdirectory(UAM_UDP_Library)
target_link_libraries(MyApp PRIVATE UamUdpTransport)
```

Include [`Uam/UamDriver.h`](include/Uam/UamDriver.h). Create one `UamUdpLib::Driver` per sensor and call its methods sequentially on the same thread.

1. Use `SetDataCallback()` to register a callback for completed scans. Use `SetSensorInformationCallback()` for operating status and `SetErrorCallback()` for receive errors.
2. Call `Open(sensorIp, localPort, timeoutMs)` to open the connection, then `Start(mode)` to start measurement.
3. While measuring, call `MeasuringData()` at intervals **shorter than 30 ms**. It returns without waiting and can return `false` when no data is available.
4. Call `Stop()` to request and confirm a stop (UR03), then `Close()` to release the socket.

| Mode (`UamUdpLib::SCAN_MODE_T`) | Command | Data |
| --- | --- | --- |
| `DISTANCE` | UR00 | Distance |
| `DISTANCE_AND_LEVEL` | UR01 | Distance and level |
| `HIGH_RESOLUTION_DISTANCE` | UR02 | High-resolution distance |

Callbacks run during `MeasuringData()`. Distances and levels are raw sensor values. Copy any data you need to keep before the callback returns.

`Start()` and `Stop()` use a **fixed 1000 ms reply deadline**. The third argument to `Open()` sets the inactivity timeout during measurement (default 1000 ms). Set it to zero or less to disable inactivity monitoring.

If an operation fails, call `GetLastErrorEvent()` to check the latest error.
