cmake_minimum_required(VERSION 3.19)

set(TARGET_NAME "elephant_gap9_aanc")

# CMake GAP SDK setup
# Sanity check for GAP_SDK_HOME
if(NOT DEFINED ENV{GAP_SDK_HOME})
    message(FATAL_ERROR "Missing GAP_SDK_HOME. Did you run 'source sourceme.sh'?")
endif()
include($ENV{GAP_SDK_HOME}/utils/cmake/setup.cmake)

###############################################################################
# APP Options
###############################################################################
LIST(APPEND TARGET_SRCS
     $ENV{SFU_RUNTIME}/sfu_pmsis_runtime.c
     $ENV{SFU_RUNTIME}/SFU_RT.c
     fxl6408Config.c
     main.c
     powerManagement.c
     audioPeriphriels.c
     graphs.c
     uartConfig.c
     volume.c
     dac.c
     adc.c
     resetPin.c
     max17048.c
     fal_limiter.c
     fal_audio_architecture.c
     tone_stream/tone_stream.c
     $ENV{GAP_SDK_HOME}/rtos/pmsis/bsp/gpio/fxl6408/fxl6408.c
     $ENV{GAP_SDK_HOME}/rtos/pmsis/bsp/boards/src/bsp_elephant.c
)

###############################################################################
# Calculate frequency values from Kconfig
###############################################################################
math(EXPR FREQ_CL_MHZ "${CONFIG_FREQ_CL}/1000/1000")
math(EXPR FREQ_FC_MHZ "${CONFIG_FREQ_FC}/1000/1000")
math(EXPR FREQ_SFU_MHZ "${CONFIG_FREQ_SFU}/1000/1000")
math(EXPR FREQ_PE_MHZ "${CONFIG_FREQ_PE}/1000/1000")

LIST(APPEND APP_COMPILE_OPTIONS
    -I$ENV{SFU_RUNTIME}/include
    -I${TILER_INC}
    -I${TILER_EMU_INC}
    -I${CMAKE_CURRENT_SOURCE_DIR}
    -I${CMAKE_BINARY_DIR}
    -I$ENV{GAP_H_INC}
    -I$ENV{GAP_SDK_HOME}/rtos/pmsis/bsp/gpio/fxl6408/include
    -I$ENV{GAP_SDK_HOME}/rtos/pmsis/bsp/boards/include
    ${CNN_LIB_INCLUDE}
    -I${NN_DIR}
    -I$ENV{GAP_SDK_HOME}/libs/gap_lib/include
    -O3
    -DPERF
    -DSTACK_SIZE=${CONFIG_CL_MASTER_CORE_STACK_SIZE}
    -DSLAVE_STACK_SIZE=${CONFIG_CL_SLAVE_CORE_STACK_SIZE}
    -DFREQ_PE=${FREQ_PE_MHZ}
    -DFREQ_CL=${FREQ_CL_MHZ}
    -DFREQ_FC=${FREQ_FC_MHZ}
    -DFREQ_SFU=${FREQ_SFU_MHZ}
    -DVOLTAGE=${CONFIG_VOLTAGE}
    -DCONFIG_DRIVER_FXL6408
    -DPAD_FXL6408_EVK_3V3=PI_PAD_000
)

###############################################################################
# Feature Flags
###############################################################################
if(CONFIG_WITH_AANC)
    list(APPEND APP_COMPILE_OPTIONS -DAANC=1)
endif()

if(CONFIG_BT_ENABLED)
    list(APPEND APP_COMPILE_OPTIONS -DBT_ENABLED=1)
endif()

if(CONFIG_MUTE_FEATURE_ENABLED)
    list(APPEND APP_COMPILE_OPTIONS -DMUTE_FEATURE_ENABLED=1)
endif()

list(APPEND TARGET_CFLAGS -Wno-builtin-declaration-mismatch)

list(APPEND GAPY_RUNNER_ARGS
    --flash-property=${CMAKE_CURRENT_SOURCE_DIR}/lib/aancModel_L3_Flash_Const.dat@mram:readfs_mram:files)

project(${TARGET_NAME} C ASM)
add_executable(${TARGET_NAME} ${TARGET_SRCS})
target_compile_options(${TARGET_NAME} PUBLIC ${APP_COMPILE_OPTIONS})

###############################################################################
# Cup Selection
###############################################################################
if(CONFIG_COMPILE_LEFT_CUP)
    target_compile_options(${TARGET_NAME} PRIVATE -DIS_LEFT_CUP=1)
endif()

sfu_add_graphs(${TARGET_NAME} SOURCE ${CMAKE_CURRENT_SOURCE_DIR}/Graph.src)

target_link_libraries(${TARGET_NAME} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/lib/libElevearAanc.a")
target_include_directories(${TARGET_NAME} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/lib")

setupos(${TARGET_NAME})
