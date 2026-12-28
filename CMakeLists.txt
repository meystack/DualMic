cmake_minimum_required(VERSION 3.22)
if(WIN32)
  set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()
project(DualMic VERSION 2.1.1 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(S "${CMAKE_CURRENT_SOURCE_DIR}/vendor/sonobus")
if(NOT EXISTS "${S}/deps/juce/CMakeLists.txt")
  message(FATAL_ERROR "Run git submodule update --init --depth 1 before configuring")
endif()
if(MSVC)
  add_compile_options(/utf-8 /MP4 /bigobj)
elseif(APPLE)
  enable_language(OBJCXX)
  set(CMAKE_OBJCXX_STANDARD 17)
  set(CMAKE_OBJCXX_STANDARD_REQUIRED ON)
else()
  message(FATAL_ERROR "The supported hosts are Windows and macOS")
endif()
set(JUCE_SRC "${S}/deps/juce")
if(APPLE)
  # JUCE 7.0.8 calls CGWindowListCreateImage, unavailable in the macOS 15 SDK.
  # Compile an isolated copy for juceaide and the app. DualMic needs no screen capture.
  file(COPY "${JUCE_SRC}" DESTINATION "${CMAKE_CURRENT_BINARY_DIR}/compat")
  set(JUCE_SRC "${CMAKE_CURRENT_BINARY_DIR}/compat/juce")
  find_package(Python3 3.9 REQUIRED COMPONENTS Interpreter)
  execute_process(COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/drivers/macos/prepare.py" "${JUCE_SRC}"
                  COMMAND_ERROR_IS_FATAL ANY)
  set(WINDOWING "${JUCE_SRC}/modules/juce_gui_basics/native/juce_Windowing_mac.mm")
  file(READ "${WINDOWING}" MAC_WINDOW_CODE)
  string(FIND "${MAC_WINDOW_CODE}" "static Image createNSWindowSnapshot" START)
  string(FIND "${MAC_WINDOW_CODE}" "Image createSnapshotOfNativeWindow" END)
  if(START LESS 0 OR END LESS_EQUAL START)
    message(FATAL_ERROR "Unexpected JUCE native snapshot implementation")
  endif()
  string(SUBSTRING "${MAC_WINDOW_CODE}" 0 ${START} PREFIX)
  string(SUBSTRING "${MAC_WINDOW_CODE}" ${END} -1 SUFFIX)
  file(WRITE "${WINDOWING}" "${PREFIX}static Image createNSWindowSnapshot (NSWindow*) { return {}; }\n\n${SUFFIX}")
endif()
add_subdirectory("${JUCE_SRC}" juce EXCLUDE_FROM_ALL)
juce_add_modules("${S}/deps/ff_meters")
set(MAC_PLIST "<plist><dict><key>LSUIElement</key><true/><key>NSLocalNetworkUsageDescription</key><string>DualMic uses your local network to find your paired microphone and stream audio.</string><key>NSBonjourServices</key><array><string>_dualmic._udp</string></array></dict></plist>")
if(APPLE)
  set(DUALMIC_MAC_VERSION VERSION 2.2.1)
endif()
juce_add_plugin(DualMic
  ${DUALMIC_MAC_VERSION}
  COMPANY_NAME "DualMic" BUNDLE_ID "io.github.meystack.dualmic"
  IS_SYNTH FALSE NEEDS_MIDI_INPUT FALSE NEEDS_MIDI_OUTPUT FALSE
  MICROPHONE_PERMISSION_ENABLED TRUE
  MICROPHONE_PERMISSION_TEXT "Share the microphone with your selected computer on the local network."
  ICON_BIG resources/dualmic.png
  NEEDS_WEB_BROWSER FALSE PLIST_TO_MERGE "${MAC_PLIST}"
  PLUGIN_MANUFACTURER_CODE Mysk PLUGIN_CODE Dmic
  FORMATS Standalone DESCRIPTION "DualMic" PRODUCT_NAME "DualMic")
juce_generate_juce_header(DualMic)
set(AOO "${S}/deps/aoo")
set(SB "${S}/Source")
target_sources(DualMic PRIVATE
  src/SonoStandaloneFilterApp.cpp src/SonobusPluginProcessor.cpp src/Discovery.cpp
  ${SB}/ChannelGroup.cpp ${SB}/EffectParams.cpp ${SB}/LatencyMeasurer.cpp
  ${SB}/Metronome.cpp ${SB}/RunCumulantor.cpp ${SB}/Soundboard.cpp ${SB}/SoundboardChannelProcessor.cpp
  ${AOO}/lib/src/client.cpp ${AOO}/lib/src/codec_opus.cpp ${AOO}/lib/src/codec_pcm.cpp
  ${AOO}/lib/src/common.cpp ${AOO}/lib/src/net_utils.cpp ${AOO}/lib/src/server.cpp
  ${AOO}/lib/src/sink.cpp ${AOO}/lib/src/source.cpp ${AOO}/lib/src/sync.cpp ${AOO}/lib/src/time.cpp
  ${AOO}/deps/md5/md5.c
  ${AOO}/deps/oscpack/osc/OscOutboundPacketStream.cpp ${AOO}/deps/oscpack/osc/OscPrintReceivedElements.cpp
  ${AOO}/deps/oscpack/osc/OscReceivedElements.cpp ${AOO}/deps/oscpack/osc/OscTypes.cpp)
target_include_directories(DualMic PRIVATE src platform third_party/mdns ${SB} ${AOO}/lib ${AOO}/deps)
if(WIN32)
  # JUCE 7 only tracks the icon here. Rebuild Explorer's version info on version changes too.
  get_target_property(juce_code DualMic JUCE_GENERATED_SOURCES_DIRECTORY)
  get_target_property(juce_info DualMic JUCE_INFO_FILE)
  add_custom_command(OUTPUT "${juce_code}/DualMic_resources.rc" APPEND DEPENDS "${juce_info}")
  target_sources(DualMic PRIVATE ${SB}/CrossPlatformUtilsWindows.cpp platform/Windows.cpp)
  target_include_directories(DualMic PRIVATE ${S}/deps/windows)
  target_compile_definitions(DualMic PUBLIC _USE_MATH_DEFINES WINVER=0x0A00 _WIN32_WINNT=0x0A00 JUCE_USE_WINDOWS_MEDIA_FORMAT=1 JUCE_WASAPI=1 JUCE_DIRECTSOUND=0)
  target_link_libraries(DualMic PUBLIC "${S}/deps/windows/Release/opus.lib" shell32 ole32 uuid user32 gdi32 iphlpapi ws2_32)
elseif(APPLE)
  target_sources(DualMic PRIVATE ${SB}/CrossPlatformUtilsMac.mm platform/Mac.mm)
  target_include_directories(DualMic PRIVATE ${S}/deps/mac/include)
  target_link_libraries(DualMic PUBLIC "${S}/deps/mac/lib/libopus.a" "-framework ServiceManagement" "-framework Cocoa")
endif()
target_compile_definitions(DualMic PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0
  JUCE_DISPLAY_SPLASH_SCREEN=0 JUCE_USE_CUSTOM_PLUGIN_STANDALONE_APP=1 JUCE_ASIO=0
  FF_AUDIO_ALLOW_ALLOCATIONS_IN_MEASURE_BLOCK=0 SONOBUS_BUILD_VERSION="1.7.2"
  USE_CODEC_OPUS=1 AOO_TIMEFILTER_CHECK=0 AOO_STATIC)
juce_add_binary_data(DualMicAssets SOURCES
  ${S}/images/bar_click.wav ${S}/images/beat_click.wav ${S}/images/lgc_bar.wav resources/Default.settings)
target_link_libraries(DualMic PRIVATE juce::juce_audio_utils juce::juce_dsp juce::juce_cryptography
  juce::juce_audio_plugin_client ff_meters DualMicAssets PUBLIC juce::juce_recommended_config_flags)
include(CTest)
if(BUILD_TESTING)
  add_executable(policy_tests tests/policy.cpp)
  target_include_directories(policy_tests PRIVATE src)
  add_test(NAME routing_policy COMMAND policy_tests)
  add_executable(mac_route_tests tests/mac_route.cpp)
  add_dependencies(policy_tests mac_route_tests)
  add_test(NAME mac_route_policy COMMAND mac_route_tests)
  if(APPLE)
    add_executable(mac_process_tests tests/mac_process.cpp)
    target_include_directories(mac_process_tests PRIVATE platform)
    target_link_libraries(mac_process_tests PRIVATE juce::juce_core)
    target_compile_definitions(mac_process_tests PRIVATE JUCE_USE_CURL=0 JUCE_WEB_BROWSER=0)
    add_test(NAME mac_child_process_reaping COMMAND mac_process_tests)
    set_tests_properties(mac_child_process_reaping PROPERTIES TIMEOUT 60)
  endif()
endif()
