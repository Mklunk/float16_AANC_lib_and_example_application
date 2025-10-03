cmake_minimum_required(VERSION 3.19)

set(TARGET_NAME "elephant_gap9_aanc")

include($ENV{GAP_SDK_HOME}/utils/cmake/setup.cmake)

###############################################################################
# APP Options
###############################################################################
LIST(APPEND TARGET_SRCS
     $ENV{SFU_RUNTIME}/sfu_pmsis_runtime.c
     $ENV{SFU_RUNTIME}/SFU_RT.c
     fxl6408Config.c
     main.cpp
     $ENV{GAP_SDK_HOME}/rtos/pmsis/bsp/gpio/fxl6408/fxl6408.c
     $ENV{GAP_SDK_HOME}/rtos/pmsis/bsp/boards/src/bsp_elephant.c
)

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
    -DCONFIG_DRIVER_FXL6408
    -DPAD_FXL6408_EVK_3V3=PI_PAD_000
)


list(APPEND TARGET_CFLAGS -Wno-builtin-declaration-mismatch)

list(APPEND GAPY_RUNNER_ARGS
    --flash-property=${CMAKE_CURRENT_SOURCE_DIR}/lib/aancModel_L3_Flash_Const.dat@mram:readfs_mram:files)

project(${TARGET_NAME} C CXX ASM)
add_executable(${TARGET_NAME} ${TARGET_SRCS})
target_compile_options(${TARGET_NAME} PUBLIC ${APP_COMPILE_OPTIONS})
sfu_add_graphs(${TARGET_NAME} SOURCE ${CMAKE_CURRENT_SOURCE_DIR}/Graph.src)

target_link_libraries(${TARGET_NAME} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/lib/libElevearAanc.a")
target_include_directories(${TARGET_NAME} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/lib")

setupos(${TARGET_NAME})
