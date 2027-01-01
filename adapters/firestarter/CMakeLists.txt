if(NOT EXISTS ${FIRESTARTER_FW}/src/proms)
  message(FATAL_ERROR "${FIRESTARTER_FW} is not a checkout of firestarter_fw: it has no src/proms")
endif()

FetchContent_Declare(arduinofake
  GIT_REPOSITORY https://github.com/FabioBatSilva/ArduinoFake.git
  GIT_TAG 0.4.0
  SOURCE_SUBDIR none)
FetchContent_MakeAvailable(arduinofake)
file(GLOB_RECURSE ARDUINOFAKE_SOURCES ${arduinofake_SOURCE_DIR}/src/*.cpp ${arduinofake_SOURCE_DIR}/src/*.c)
add_library(arduinofake STATIC ${ARDUINOFAKE_SOURCES})
target_include_directories(arduinofake PUBLIC ${arduinofake_SOURCE_DIR}/src)
target_compile_options(arduinofake PRIVATE -w)

# The firmware code under test. fw_registers.cpp holds the shield register
# code of the firmware.
file(GLOB FW_PROMS CONFIGURE_DEPENDS ${FIRESTARTER_FW}/src/proms/*.cpp ${FIRESTARTER_FW}/src/proms/*.c)
set(FW_SOURCES
  ${FW_PROMS}
  ${FIRESTARTER_FW}/src/boards/rurp_serial_utils.cpp
  ${FIRESTARTER_FW}/src/boards/rurp_serial_port_arduino.cpp
  ${FIRESTARTER_FW}/src/boards/rurp_revision_adc.cpp
  ${FIRESTARTER_FW}/src/command_decoder.c
  ${FIRESTARTER_FW}/src/operation_utils.cpp
  ${FIRESTARTER_FW}/src/eprom_operations.cpp
  ${FIRESTARTER_FW}/src/rurp_voltage_math.c
  ${FIRESTARTER_FW}/src/rurp_config_migrate.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/fw_registers.cpp)
# The options of the native build of the firmware.
set(FW_DEFINITIONS RURP_HAS_VPP_DAC=0 RURP_BOARD_NAME="native" EPROM_PROGRAM_GROUP=8 MONITOR_SPEED=250000
  HARDWARE_REVISION DEV_TOOLS=1)

# The tests. Only this program gives the state of a test.
add_executable(protocol_tests firestarter.cpp ${FW_SOURCES})
target_include_directories(protocol_tests PRIVATE ${FIRESTARTER_FW}/include)
target_compile_definitions(protocol_tests PRIVATE ${FW_DEFINITIONS})
target_compile_options(protocol_tests PRIVATE -w)
target_link_libraries(protocol_tests PRIVATE protocol_suite shields arduinofake)
set_target_properties(protocol_tests PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})

# ---- The timed builds: one for each MCU board (perf.h) ---------------------
# Each one compiles the firmware with the options of the board that change
# the code path or the waits (platformio.ini and rurp_platform.h of the
# firmware), and adds the costs of the board (mcu/<board>.h) to the clock.
set(MCU_BOARDS micropetal leonardo uno uno328pb)
set(MCU_OPTIONS_micropetal DATA_BUFFER_SIZE=4096 RURP_STREAMED_READ=1 RURP_DEFAULT_READ_STROBE_US=1
  RURP_HAS_LATCH_WRITE=1)
set(MCU_OPTIONS_leonardo DATA_BUFFER_SIZE=1536 RURP_STREAMED_READ=1)
set(MCU_OPTIONS_uno DATA_BUFFER_SIZE=1024 SERIAL_ON_IO)
set(MCU_OPTIONS_uno328pb DATA_BUFFER_SIZE=1024 SERIAL_ON_IO)

# Only the firmware is instrumented, not the adapter, the fakes or the C++
# library.
set(PERF_INSTRUMENT -finstrument-functions)
if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
  list(APPEND PERF_INSTRUMENT -finstrument-functions-exclude-file-list=arduinofake,/usr/)
endif()

foreach(MCU ${MCU_BOARDS})
  string(TOUPPER ${MCU} MCU_UPPER)
  set(MCU_DEFINITIONS ${FW_DEFINITIONS} ${MCU_OPTIONS_${MCU}} PTEST_PERF=1 PTEST_MCU_${MCU_UPPER}=1)
  set(MCU_FLAGS -w -include ${CMAKE_CURRENT_SOURCE_DIR}/mcu/options.h)

  add_library(fw_perf_${MCU} OBJECT ${FW_SOURCES})
  target_include_directories(fw_perf_${MCU} PRIVATE ${FIRESTARTER_FW}/include ${arduinofake_SOURCE_DIR}/src)
  target_compile_definitions(fw_perf_${MCU} PRIVATE ${MCU_DEFINITIONS})
  target_compile_options(fw_perf_${MCU} PRIVATE ${MCU_FLAGS} ${PERF_INSTRUMENT})

  foreach(PROGRAM protocol_tests_perf perf_calibrate)
    set(TARGET ${PROGRAM}_${MCU})
    if(PROGRAM STREQUAL "perf_calibrate")
      add_executable(${TARGET} calibrate.cpp firestarter.cpp perf.cpp $<TARGET_OBJECTS:fw_perf_${MCU}>)
      target_link_libraries(${TARGET} PRIVATE shields arduinofake)
    else()
      add_executable(${TARGET} firestarter.cpp perf.cpp $<TARGET_OBJECTS:fw_perf_${MCU}>)
      target_link_libraries(${TARGET} PRIVATE protocol_suite shields arduinofake)
    endif()
    target_include_directories(${TARGET} PRIVATE ${FIRESTARTER_FW}/include)
    target_compile_definitions(${TARGET} PRIVATE ${MCU_DEFINITIONS})
    target_compile_options(${TARGET} PRIVATE ${MCU_FLAGS})
    set_target_properties(${TARGET} PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})
    # perf.cpp finds the names of the instrumented functions in this file.
    add_custom_command(TARGET ${TARGET} POST_BUILD
      COMMAND sh -c "'${CMAKE_NM}' -C --defined-only '$<TARGET_FILE:${TARGET}>' > '$<TARGET_FILE:${TARGET}>.syms'"
      VERBATIM)
  endforeach()
endforeach()
