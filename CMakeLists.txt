cmake_minimum_required(VERSION 3.20)

project(UamUdpLibrary VERSION 0.2.0 LANGUAGES CXX)

# \~japanese ライブラリの標準エラー出力を、ビルド時に切り替える。
# \~english Select whether the library writes errors to standard error at build time.
option(UAM_ENABLE_CONSOLE_ERRORS "Enable library console error output" ON)

## \~japanese
## \brief C++11とコンパイラに応じた警告設定を適用する。
## \param targetName 構成する既存ターゲット。
## \~english
## \brief Apply C++11 and compiler-specific warning settings.
## \param targetName Existing target to configure.
## \~
function(ConfigureUamTarget targetName)
    set_target_properties(${targetName} PROPERTIES
        CXX_STANDARD 11
        CXX_STANDARD_REQUIRED YES
        CXX_EXTENSIONS NO
    )
    if(MSVC)
        target_compile_options(${targetName} PRIVATE /W4 /WX /EHsc)
        # \~japanese VS2015では、UTF-8の日本語コメントによる文字コードの警告だけを出さない。
        # \~english On VS2015, hide only encoding warnings caused by UTF-8 Japanese comments.
        if(MSVC_VERSION LESS 1910)
            target_compile_options(${targetName} PRIVATE /wd4819)
        else()
            target_compile_options(${targetName} PRIVATE /utf-8 /permissive-)
        endif()
    else()
        target_compile_options(${targetName} PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion -Werror
        )
    endif()
endfunction()

set(UAM_LIBRARY_SOURCES
    src/UamDriver.cpp
    src/internal/connection/ReceiveRingBuffer.cpp
    src/internal/connection/UamUdpConnection.cpp
    src/internal/diagnostics/ConsoleError.cpp
    src/internal/platform/SocketPlatform.cpp
    src/internal/protocol/RequestBuilder.cpp
    src/internal/protocol/PacketReader.cpp
    src/internal/protocol/PacketValidator.cpp
    src/internal/protocol/parser/StatusParser.cpp
    src/internal/protocol/parser/ScanDataParser.cpp
    src/internal/protocol/ScanContextManager.cpp
)

## \~japanese \brief 公開ヘッダとOSリンク設定をそろえる。 \param targetName 既存ターゲット。
## \~english \brief Configure public headers and OS linking. \param targetName Existing target. \~
function(ConfigureUamLibrary targetName)
    ConfigureUamTarget(${targetName})
    target_compile_definitions(${targetName} PRIVATE UAM_ENABLE_CONSOLE_ERRORS=$<BOOL:${UAM_ENABLE_CONSOLE_ERRORS}>)
    target_include_directories(${targetName}
        PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include"
        PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src"
    )
    set_target_properties(${targetName} PROPERTIES POSITION_INDEPENDENT_CODE YES)
    if(WIN32)
        target_compile_definitions(${targetName} PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
        target_link_libraries(${targetName} PUBLIC ws2_32)
    endif()
endfunction()

# \~japanese 利用側の既存リンク名は維持する。ライブラリはスレッドを生成しない。
# \~english Preserve the existing consumer link target; the library creates no threads.
add_library(UamUdpTransport STATIC ${UAM_LIBRARY_SOURCES} src/internal/platform/SocketPlatformOperations.cpp)
ConfigureUamLibrary(UamUdpTransport)

option(UAM_BUILD_EXAMPLES "Build the sensor console sample" ON)
if(UAM_BUILD_EXAMPLES)
    add_executable(UamSensorSample examples/UamSensorSample.cpp)
    ConfigureUamTarget(UamSensorSample)
    target_link_libraries(UamSensorSample PRIVATE UamUdpTransport)
    if(WIN32)
        target_compile_definitions(UamSensorSample PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
    endif()
endif()
