cmake_minimum_required(VERSION 3.20)
project(zephcore_host_tests LANGUAGES C CXX)

option(ZEPHCORE_TEST_SANITIZERS "Enable host address/undefined behavior sanitizers" OFF)
set(PRODUCTION "${CMAKE_CURRENT_LIST_DIR}/../zephcore")
find_package(Python3 REQUIRED COMPONENTS Interpreter)
set(LR11XX_DRIVER "${PRODUCTION}/patches/zephyr-new/drivers/lora/lr11xx/lr11xx_lora.c")
set(LR20XX_DRIVER "${PRODUCTION}/patches/zephyr-new/drivers/lora/lr20xx/lr20xx_lora.c")
set(LR11XX_HAL "${PRODUCTION}/patches/zephyr-new/drivers/lora/lr11xx/lr11xx_hal_zephyr.c")
set(LR11XX_EXTRACT "${CMAKE_CURRENT_LIST_DIR}/support/extract_lr11xx.py")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${LR11XX_DRIVER}" "${LR20XX_DRIVER}" "${LR11XX_HAL}" "${LR11XX_EXTRACT}")
execute_process(COMMAND "${Python3_EXECUTABLE}" "${LR11XX_EXTRACT}"
  "${LR11XX_DRIVER}" "${CMAKE_CURRENT_BINARY_DIR}/lr11xx_rx.inc" "${LR11XX_HAL}"
  COMMAND_ERROR_IS_FATAL ANY)
set(SX126X_PATCH "${PRODUCTION}/patches/zephyr/0003-lora-sx126x-native.patch")
set(RSSI_SOURCES "${PRODUCTION}/app/CompanionMesh.cpp" "${PRODUCTION}/helpers/CommonCLI.cpp" "${PRODUCTION}/adapters/radio/LoRaRadio.cpp" "${SX126X_PATCH}")
set(RSSI_EXTRACT "${CMAKE_CURRENT_LIST_DIR}/support/extract_packet_rssi.py")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${RSSI_SOURCES} "${RSSI_EXTRACT}")
execute_process(COMMAND "${Python3_EXECUTABLE}" "${RSSI_EXTRACT}" ${RSSI_SOURCES}
  "${CMAKE_CURRENT_BINARY_DIR}/packet_rssi.inc" COMMAND_ERROR_IS_FATAL ANY)
set(LORA_RADIO_ZC "${PRODUCTION}/patches/zephyr-new/drivers/lora/native/common/lora_radio_zc.c")
set(SX126X_ZC "${PRODUCTION}/patches/zephyr-new/drivers/lora/native/sx126x/sx126x_zc.c")
set(LORA_RADIO_PATCH "${PRODUCTION}/patches/zephyr/0021-lora-radio-hooks.patch")
set(LBM_PATCH "${PRODUCTION}/patches/zephyr/0022-lora-lbm-rx-header-crc.patch")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
  "${SX126X_PATCH}" "${LORA_RADIO_ZC}" "${SX126X_ZC}" "${LBM_PATCH}" "${LORA_RADIO_PATCH}"
  "${CMAKE_CURRENT_LIST_DIR}/support/extract_sx126x_helpers.py")
execute_process(COMMAND "${Python3_EXECUTABLE}"
  "${CMAKE_CURRENT_LIST_DIR}/support/extract_sx126x_helpers.py"
  "${SX126X_PATCH}" "${CMAKE_CURRENT_BINARY_DIR}/sx126x_helpers.inc"
  "${LORA_RADIO_ZC}" "${CMAKE_CURRENT_BINARY_DIR}/lora_radio_zc.inc"
  "${SX126X_ZC}" "${CMAKE_CURRENT_BINARY_DIR}/sx126x_zc.inc"
  "${LBM_PATCH}" "${CMAKE_CURRENT_BINARY_DIR}/lbm_crc.inc"
  "${CMAKE_CURRENT_BINARY_DIR}/sx126x_stop.inc"
  "${LORA_RADIO_PATCH}" "${CMAKE_CURRENT_BINARY_DIR}/lora_radio_abort.inc"
  "${LR20XX_DRIVER}" "${CMAKE_CURRENT_BINARY_DIR}/lr20xx_standby.inc"
  COMMAND_ERROR_IS_FATAL ANY)
# Compile the production AX.25 command handler with host link banks and fake I/O.
set(AX25_ROLE "${PRODUCTION}/src/ax25_role.inc")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${AX25_ROLE}")
file(READ "${AX25_ROLE}" ax25_role)
string(FIND "${ax25_role}" "static int ax25_hex_digit" cli_start)
string(FIND "${ax25_role}" "#endif" cli_end REVERSE)
math(EXPR cli_len "${cli_end} - ${cli_start}")
string(SUBSTRING "${ax25_role}" ${cli_start} ${cli_len} ax25_cli)
file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/ax25_cli.inc" "${ax25_cli}")
add_executable(zephcore_unit
  unit/main.cpp
  unit/packet_tests.cpp
  unit/policy_tests.cpp
  unit/charge_indicator_tests.cpp
  unit/filter_tests.cpp
  unit/manual_filter_tests.cpp
  ${PRODUCTION}/helpers/ManualFilter.cpp
  unit/radiacode_tests.cpp
  ${PRODUCTION}/helpers/FwdFilter.cpp
  unit/forwarder_rules_tests.cpp
  ${PRODUCTION}/helpers/ForwarderRules.cpp
  unit/forwarder_policy_tests.cpp
  ${PRODUCTION}/helpers/ForwarderPolicy.cpp
  unit/twin_guard_tests.cpp
  ${PRODUCTION}/helpers/TwinGuard.cpp
  unit/pool_tests.cpp
  unit/contention_tests.cpp
  unit/advert_tests.cpp
  unit/dispatcher_tests.cpp
  unit/identity_tests.cpp
  unit/timesync_tests.cpp
  unit/clock_slew_tests.cpp
  unit/helper_tests.cpp
  unit/radio_tests.cpp
  unit/sx126x_heltec_tests.cpp
  unit/lr11xx_rx_tests.cpp
  support/lr11xx_rx.c
  unit/sx126x_rx_gate_tests.cpp
  unit/sx126x_stop_tests.cpp
  unit/packet_rssi_tests.cpp
  unit/lora_radio_abort_tests.cpp
  unit/lr20xx_standby_tests.cpp
  unit/sx126x_zc_tests.cpp
  unit/lbm_crc_tests.cpp
  unit/lora_timing_tests.cpp
  unit/prefs_codec_tests.cpp
  unit/prefs_json_tests.cpp
  unit/lpp_tests.cpp
  unit/time_series_tests.cpp
  ${PRODUCTION}/helpers/sensors/TimeSeriesData.cpp
  unit/sensor_rules_tests.cpp
  ${PRODUCTION}/helpers/sensors/SensorRules.cpp
  unit/telemetry_text_tests.cpp
  unit/gps_cli_text_tests.cpp
  unit/gps_sky_tests.cpp
  unit/gsv_probe_tests.cpp
  unit/gps_pair_tests.cpp
  unit/gps_guard_tests.cpp
  unit/gnss_utc_tests.cpp
  unit/kiss_modem_tests.cpp
  unit/companion_serial_tests.cpp
  unit/usb_vbus_tests.cpp
  unit/route_hold_tests.cpp
  unit/ax25_cli_tests.cpp
  unit/ax25_link_tests.cpp
  unit/ax25_digi_tests.cpp
  ${PRODUCTION}/app/Ax25Link.cpp
  ${PRODUCTION}/app/Ax25Digi.cpp
  unit/wa8ded_tests.cpp
  ${PRODUCTION}/app/Wa8dedHost.cpp
  unit/chat_contacts_tests.cpp
  unit/client_acl_tests.cpp
  unit/env_sensor_tests.cpp
  unit/eink_status_tests.cpp
  unit/dm_history_tests.cpp
  unit/screen_off_duration_tests.cpp
  support/hash_capture.cpp
  support/identity_utils_boundary.cpp
  ${PRODUCTION}/src/Dispatcher.cpp
  ${PRODUCTION}/lib/ax25/ax25.c
  ${PRODUCTION}/src/Identity.cpp
  ${PRODUCTION}/lib/monocypher/monocypher.c
  ${PRODUCTION}/lib/monocypher/monocypher-ed25519.c
  ${PRODUCTION}/src/Packet.cpp
  ${PRODUCTION}/src/StaticPoolPacketManager.cpp
  ${PRODUCTION}/src/Mesh.cpp
  ${PRODUCTION}/helpers/BaseChatMesh.cpp
  ${PRODUCTION}/src/ContentionTracker.cpp
  ${PRODUCTION}/helpers/AdvertDataHelpers.cpp
  ${PRODUCTION}/helpers/MeshTimeSync.cpp
  ${PRODUCTION}/helpers/battery_curve.c
  ${PRODUCTION}/adapters/radio/CadController.cpp
  ${PRODUCTION}/helpers/PrefsCodec.cpp
  ${PRODUCTION}/helpers/PrefsJson.cpp
  ${PRODUCTION}/helpers/ConfigSerializer.cpp
  ${PRODUCTION}/helpers/ui/telemetry_text.cpp
  ${PRODUCTION}/helpers/gps_cli_text.cpp
  ${PRODUCTION}/helpers/gps_guard.cpp
  ${PRODUCTION}/helpers/ClientACL.cpp
  ${PRODUCTION}/helpers/compat/ZephyrFS.cpp
  ${PRODUCTION}/helpers/ui-button/eink_status.c
  ${PRODUCTION}/helpers/ui-button/gps_page.c
  ${PRODUCTION}/helpers/ui-button/eink_nearby.c
  ${PRODUCTION}/helpers/ui-button/dm_history.c
  ${PRODUCTION}/helpers/ui/eink_font.c
  ${PRODUCTION}/helpers/ui/display_charset.c
  ${PRODUCTION}/app/KissModem.cpp
  ${PRODUCTION}/app/Ax25Kiss.cpp
  ${PRODUCTION}/adapters/sensors/ZephyrEnvSensors.cpp
  ${PRODUCTION}/adapters/sensors/radiacode_proto.c
)
set_property(SOURCE ${PRODUCTION}/helpers/ui-button/eink_status.c APPEND PROPERTY
  COMPILE_DEFINITIONS FIRMWARE_VERSION="9.8.7-zinkcore+lbtlog" FIRMWARE_BUILD_DATE="2026 Jan 02")
set_property(SOURCE ${PRODUCTION}/helpers/ui/display_charset.c
  ${PRODUCTION}/helpers/ui-button/gps_page.c
  ${PRODUCTION}/helpers/ui-button/eink_nearby.c APPEND PROPERTY
  COMPILE_DEFINITIONS CONFIG_ZEPHCORE_UI_EINK_STATUS=1)
target_compile_features(zephcore_unit PRIVATE cxx_std_17)
target_compile_definitions(zephcore_unit PRIVATE CONFIG_ZEPHCORE_PACKET_LOGGING=0
  CONFIG_ZEPHCORE_AX25=1 CONFIG_ZEPHCORE_AX25_LINK=1 CONFIG_ZEPHCORE_WA8DED=1
  CONFIG_ZEPHCORE_UI_DESIGN_JOYSTICK=1 CONFIG_ZEPHCORE_UI_DESIGN_BUTTON=0)
set_source_files_properties(${PRODUCTION}/adapters/sensors/ZephyrEnvSensors.cpp
  PROPERTIES COMPILE_DEFINITIONS "CONFIG_SENSOR=1;CONFIG_PM_DEVICE=1;CONFIG_ZEPHCORE_SENSORS_LOG_LEVEL=0")
target_include_directories(zephcore_unit PRIVATE
  "${CMAKE_CURRENT_BINARY_DIR}" support unit ${PRODUCTION} ${PRODUCTION}/include ${PRODUCTION}/helpers ${PRODUCTION}/helpers/compat
  ${PRODUCTION}/lib/monocypher
  ${PRODUCTION}/adapters/radio
  ${PRODUCTION}/adapters/sensors
  ${PRODUCTION}/helpers/ui
  ${PRODUCTION}/patches/zephyr-new/include ${PRODUCTION}/patches/zephyr-new/drivers/lora/lr11xx)
function(zephcore_test_options target)
  if(MSVC)
    target_compile_options(${target} PRIVATE /W4)
  else()
    target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
  endif()
  if(ZEPHCORE_TEST_SANITIZERS)
    if(WIN32 OR MSVC)
      message(FATAL_ERROR "Use the Linux host target for address/undefined sanitizers")
    endif()
    target_compile_options(${target} PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer -fno-pie)
    target_link_options(${target} PRIVATE -fsanitize=address,undefined -no-pie)
  endif()
endfunction()
zephcore_test_options(zephcore_unit)

# Storage code on the pinned LittleFS (the west module; CI fetches it at the same revision).
set(LITTLEFS_DIR "${CMAKE_CURRENT_LIST_DIR}/../modules/fs/littlefs" CACHE PATH "littlefs source")
if(EXISTS "${LITTLEFS_DIR}/lfs.c")
  add_executable(zephcore_fs_unit
    unit/main.cpp
    unit/fs_chunks_tests.cpp
    support/lfs/host_fs.cpp
    ${PRODUCTION}/adapters/datastore/ZephyrFsChunks.c
    ${PRODUCTION}/adapters/datastore/ZephyrFsUtil.c
    ${LITTLEFS_DIR}/lfs.c
    ${LITTLEFS_DIR}/lfs_util.c
  )
  target_compile_features(zephcore_fs_unit PRIVATE cxx_std_17)
  target_compile_definitions(zephcore_fs_unit PRIVATE LFS_NO_DEBUG LFS_NO_WARN LFS_NO_ERROR)
  target_include_directories(zephcore_fs_unit PRIVATE
    support/lfs support unit ${PRODUCTION}/adapters/datastore ${LITTLEFS_DIR})
  zephcore_test_options(zephcore_fs_unit)
  # Zephyr's littlefs fork uses the Zephyr toolchain's __maybe_unused.
  set_source_files_properties(${LITTLEFS_DIR}/lfs.c ${LITTLEFS_DIR}/lfs_util.c PROPERTIES
    COMPILE_OPTIONS "-w" COMPILE_DEFINITIONS "__maybe_unused=__attribute__((unused))")
else()
  message(WARNING "littlefs not found at ${LITTLEFS_DIR}: zephcore_fs_unit is not built")
endif()
