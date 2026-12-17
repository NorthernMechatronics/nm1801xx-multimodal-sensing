cmake_policy(SET CMP0048 NEW)
cmake_minimum_required(VERSION 3.13.0)

get_filename_component(APPLICATION ${CMAKE_CURRENT_SOURCE_DIR} NAME_WE)

if (NOT "$ENV{APPLICATION_NAME}" STREQUAL "")
    set(APPLICATION_NAME $ENV{APPLICATION_NAME})
else()
    set(APPLICATION_NAME ${APPLICATION}_${CMAKE_VARIANT_BSP}_${CMAKE_BUILD_TYPE})
endif()

option(CLI_ENABLE "" ON)

option(BSP_NM180410 "" OFF)
option(BSP_NM180411 "" OFF)
option(BSP_PCB2004950 "" OFF)

option(FEATURE_RAT_BLE_ENABLE "" ON)
option(FEATURE_RAT_LORAWAN_ENABLE "" OFF)
option(FEATURE_RAT_LORA_MESH_ENABLE "" ON)
option(FEATURE_TFLM_ENABLE "" ON)

if (BSP_NM180410)
add_definitions(-DBSP_NM180410)
set(NM_FAMILY "nm1801xx")
set(NM_TARGET "nm180100")
set(BSP_TARGET_DIR nm180410 CACHE STRING "" FORCE)
endif()

if (BSP_NM180411)
add_definitions(-DBSP_NM180411)
set(NM_FAMILY "nm1801xx")
set(NM_TARGET "nm180110")
set(BSP_TARGET_DIR nm180411 CACHE STRING "" FORCE)
endif()

if (BSP_PCB2004950)
add_definitions(-DBSP_PCB2004950)
set(NM_FAMILY "nm1801xx")
set(NM_TARGET "nm180100")
set(BSP_TARGET_DIR pcb2004950 CACHE STRING "" FORCE)
endif()

if (FEATURE_RAT_LORAWAN_ENABLE)
add_definitions(-DRAT_LORAWAN_ENABLE)
endif()

if (FEATURE_RAT_LORA_MESH_ENABLE)
add_definitions(-DRAT_MESH_ENABLE)
endif()

add_definitions(-DNMI)

add_subdirectory(nmsdk2)

project(${APPLICATION})

add_executable(${APPLICATION})
set_target_properties(
    ${APPLICATION}
    PROPERTIES
        OUTPUT_NAME ${APPLICATION_NAME}
        SUFFIX ".axf"
)

add_subdirectory(version)
add_subdirectory(bsp/${NM_FAMILY})
add_subdirectory(comms/protobuf)

if (BUILD_HAL)
    add_dependencies(${APPLICATION} hal)
endif()

if (BUILD_RTOS)
    add_dependencies(${APPLICATION} rtos)
endif()

if (BUILD_LORAWAN)
    add_dependencies(${APPLICATION} lorawan)
endif()

if (BUILD_LORA_MESH)
    add_dependencies(${APPLICATION} lrm)
endif()

if (BUILD_TFLM)
    add_dependencies(${APPLICATION} tflm)
endif()

target_link_libraries(
    ${APPLICATION}
    PUBLIC
        -T${TARGET_LINK_SCRIPT}
        -static
        -Wl,--start-group
        nm_sdk_version
        nm_app_version
        ${TFLM_LIBS}
        ${LORA_MESH_LIBS}
        ${BLE_LIBS}
        ${LORAWAN_LIBS}
        nm_protobuf
        ${CMSIS_DSP_LIB}
        ${RTOS_LIBS}
        bsp
        ${HAL_LIBS}
        -lm
        -lc
        -lgcc
        ${CMSIS_NN_LIB}
        -Wl,--end-group
        -Wl,--gc-sections
        -Wl,-Map=$<TARGET_PROPERTY:OUTPUT_NAME>.map
        -Wl,--print-memory-usage
)

target_compile_definitions(
    ${APPLICATION}
    PRIVATE

    ###################
    # LORAWAN DEFINES
    ###################
    -DFEATURE_RAT_LORAWAN_ENABLE
    -DSOFT_SE
    -DCONTEXT_MANAGEMENT_ENABLED
    ###################
)

target_include_directories(
    ${APPLICATION}
    PRIVATE
    ${HAL_INCLUDES}
    ${RTOS_INCLUDES}
    ${BSP_INCLUDES}
    ${PROJECT_SOURCE_DIR}/version
    ${PROJECT_SOURCE_DIR}
    ${SDK_DIR}/version
    ${SDK_DIR}/middleware/RTT/Config
    ${SDK_DIR}/middleware/RTT/RTT

    ${PROJECT_SOURCE_DIR}/config
    ${PROJECT_SOURCE_DIR}/ui

    ${LORA_MESH_INCLUDES}
    ${LORAWAN_INCLUDES}
    ${BLE_INCLUDES}
    ${NM_PROTOBUF_INCLUDES}

    ${CMSIS_DSP_INCLUDES}
    ${TFLM_INCLUDES}

    ${PROJECT_SOURCE_DIR}/comms/lrm

    ${PROJECT_SOURCE_DIR}/comms/lorawan
    ${PROJECT_SOURCE_DIR}/comms/lorawan/soft-se

    ${PROJECT_SOURCE_DIR}/comms/ble
    ${PROJECT_SOURCE_DIR}/comms/ble/app
    ${PROJECT_SOURCE_DIR}/comms/ble/profile
    ${PROJECT_SOURCE_DIR}/comms/ble/svc

    ${PROJECT_SOURCE_DIR}/application
    ${PROJECT_SOURCE_DIR}/application/ai
    ${PROJECT_SOURCE_DIR}/application/comms
    ${PROJECT_SOURCE_DIR}/application/comms/ble
    ${PROJECT_SOURCE_DIR}/application/comms/lorawan
    ${PROJECT_SOURCE_DIR}/application/comms/mesh
    ${PROJECT_SOURCE_DIR}/application/message

    ${PROJECT_SOURCE_DIR}/config

    ${PROJECT_SOURCE_DIR}/utils
    ${PROJECT_SOURCE_DIR}/utils/littlefs

    ${PROJECT_SOURCE_DIR}/dsp
    ${PROJECT_SOURCE_DIR}/dsp/acoustic

    ${PROJECT_SOURCE_DIR}/peripherals/gas
    ${PROJECT_SOURCE_DIR}/peripherals/imu
    ${PROJECT_SOURCE_DIR}/peripherals/pmic
    ${PROJECT_SOURCE_DIR}/peripherals/sight
)

if (CLI_ENABLE)
    add_definitions(-DCLI_ENABLE)
    set(
        CLI_SOURCES
        console_task.c
        application/application_task_cli.c
        application/comms/application_comms_cli.c
        application/message/application_message_cli.c
        gpio_cli.c
        ui/led_task_cli.c

        comms/lrm/lrm_task_cli.c
        comms/ble/ble_task_cli.c

        peripherals/gas/gas_cli.c
        peripherals/pmic/pmic_bq2515x_cli.c
        peripherals/sight/sight_cli.c
    )
endif()

if (FEATURE_RAT_LORAWAN_ENABLE)
    if (CLI_ENABLE)
        set(LORAWAN_CLI_SOURCES
            comms/lorawan/lorawan_task_cli.c
        )
    endif()
    set(LORAWAN_SOURCES
        ${LORAWAN_CLI_SOURCES}
        application/comms/lorawan/application_lorawan.c
        application/message/decoder_lorawan.c
        comms/lorawan/lorawan_task.c
        comms/lorawan/lmh_callbacks.c
        comms/lorawan/lmhp_fragmentation.c
        comms/lorawan/lorawan_se.c
        comms/lorawan/soft-se/aes.c
        comms/lorawan/soft-se/cmac.c
        comms/lorawan/soft-se/soft-se.c
    )
endif()

target_sources(
    ${APPLICATION}
    PRIVATE
    ${TARGET_STARTUP_SRC}
    ${TARGET_NEWLIB_STUB_SRC}
    ${CLI_SOURCES}
    ${LORAWAN_SOURCES}
    main.c
    application/application_task.c
    application/application_button.c
    application/application_cli.c
    application/application_led.c
    application/application_motion.c
    application/ai/application_ai.cc
    application/ai/application_dsp.c
    application/ai/acoustic_model.cc
    application/comms/mesh/application_mesh.c
    application/comms/ble/application_ble.c
    application/comms/application_comms.c
    application/message/application_message.c
    application/message/application_message_decoder.c
    application/message/decoder_ble.c
    application/message/decoder_mesh.c

    application/alert_task.c
    application/application_cfg.c
    application/application_cfg_defs.c
    application/visual_notification_task.c

    dsp/acoustic/acoustic.c
    dsp/acoustic/microphone.c
    dsp/acoustic/algo_peak_search.c
    dsp/acoustic/algo_spectrogram.c

    peripherals/gas/gas.c
    peripherals/imu/imu.c
    peripherals/pmic/pmic.c
    peripherals/sight/sight.c

    ${SDK_DIR}/middleware/RTT/RTT/SEGGER_RTT.c
    ${SDK_DIR}/middleware/RTT/RTT/SEGGER_RTT_printf.c

    ui/button_task.c
    ui/led_task.c
    ui/led_predefined_effects.c

    comms/lrm/lrm_task.c

    comms/ble/ble_task.c
    comms/ble/ble_stack.c
    comms/ble/app/ble_app_main.c
    comms/ble/app/ble_app_att.c
    comms/ble/app/ble_app_ccc.c
    comms/ble/app/ble_app_dis.c
    comms/ble/app/ble_app_dm.c
    comms/ble/profile/nm_dx_main.c
    comms/ble/svc/svc_nm_dx.c

    utils/nm_util.c
    utils/littlefs/lfs_hal.c
    utils/littlefs/lfs_util.c
    utils/littlefs/lfs.c

    config/config_store.c
)

add_custom_command(
    TARGET ${APPLICATION}
    POST_BUILD
    COMMAND echo "Creating bin file"
    COMMAND ${CMAKE_OBJCOPY} -Obinary $<TARGET_FILE_NAME:${APPLICATION}> $<TARGET_FILE_BASE_NAME:${APPLICATION}>.bin
)
