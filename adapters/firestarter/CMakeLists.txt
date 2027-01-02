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
# Each board has a cost table mcu/<board>.h and the options of its firmware
# build that change the code path or the waits (platformio.ini and
# rurp_platform.h of the firmware). The boards with the same options share
# one build of the firmware and the adapter.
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
set(PERF_FLAGS -w -include ${CMAKE_CURRENT_SOURCE_DIR}/mcu/options.h)

# A timed program of one board: the shared objects, the cost table of the
# board, and the symbol file that perf.cpp reads the function names from.
function(ptest_perf_program TARGET BOARD BUILD)
  add_executable(${TARGET} ${ARGN} $<TARGET_OBJECTS:adapter_perf_${BUILD}> $<TARGET_OBJECTS:fw_perf_${BUILD}>
    $<TARGET_OBJECTS:perf_${BOARD}>)
  target_include_directories(${TARGET} PRIVATE ${FIRESTARTER_FW}/include)
  target_compile_definitions(${TARGET} PRIVATE ${PERF_DEFINITIONS_${BUILD}})
  target_compile_options(${TARGET} PRIVATE ${PERF_FLAGS})
  target_link_libraries(${TARGET} PRIVATE shields arduinofake)
  set_target_properties(${TARGET} PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})
  add_custom_command(TARGET ${TARGET} POST_BUILD
    COMMAND sh -c "'${CMAKE_NM}' -C --defined-only '$<TARGET_FILE:${TARGET}>' > '$<TARGET_FILE:${TARGET}>.syms'"
    VERBATIM)
endfunction()

file(GLOB MCU_HEADERS CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/mcu/*.h)
list(FILTER MCU_HEADERS EXCLUDE REGEX "/options\\.h$")
foreach(HEADER ${MCU_HEADERS})
  get_filename_component(MCU ${HEADER} NAME_WE)
  if(NOT DEFINED MCU_OPTIONS_${MCU})
    message(FATAL_ERROR "mcu/${MCU}.h has no MCU_OPTIONS_${MCU} in ${CMAKE_CURRENT_LIST_FILE}")
  endif()

  # The build of the firmware and the adapter with these options.
  string(MAKE_C_IDENTIFIER "${MCU_OPTIONS_${MCU}}" OPTIONS_KEY)
  if(NOT DEFINED PERF_BUILD_${OPTIONS_KEY})
    set(PERF_BUILD_${OPTIONS_KEY} ${MCU})
    set(PERF_DEFINITIONS_${MCU} ${FW_DEFINITIONS} ${MCU_OPTIONS_${MCU}} PTEST_PERF=1)
    add_library(fw_perf_${MCU} OBJECT ${FW_SOURCES})
    add_library(adapter_perf_${MCU} OBJECT firestarter.cpp)
    foreach(LIBRARY fw_perf_${MCU} adapter_perf_${MCU})
      target_include_directories(${LIBRARY} PRIVATE ${FIRESTARTER_FW}/include)
      target_compile_definitions(${LIBRARY} PRIVATE ${PERF_DEFINITIONS_${MCU}})
      target_compile_options(${LIBRARY} PRIVATE ${PERF_FLAGS})
      target_link_libraries(${LIBRARY} PRIVATE arduinofake socket)
    endforeach()
    target_compile_options(fw_perf_${MCU} PRIVATE ${PERF_INSTRUMENT})
  endif()
  set(BUILD ${PERF_BUILD_${OPTIONS_KEY}})

  add_library(perf_${MCU} OBJECT perf.cpp)
  target_compile_definitions(perf_${MCU} PRIVATE PTEST_PERF=1 PTEST_MCU_HEADER="mcu/${MCU}.h")
  target_link_libraries(perf_${MCU} PRIVATE socket)

  ptest_perf_program(protocol_tests_perf_${MCU} ${MCU} ${BUILD})
  target_link_libraries(protocol_tests_perf_${MCU} PRIVATE protocol_suite)
  ptest_perf_program(perf_calibrate_${MCU} ${MCU} ${BUILD} calibrate.cpp)
endforeach()
