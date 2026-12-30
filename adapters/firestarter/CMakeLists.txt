if(NOT EXISTS ${FIRESTARTER_FW}/src/proms)
  message(FATAL_ERROR "${FIRESTARTER_FW} is not a checkout of firestarter_fw: it has no src/proms")
endif()

FetchContent_Declare(arduinofake
  GIT_REPOSITORY https://github.com/FabioBatSilva/ArduinoFake.git
  GIT_TAG 0.4.0
  SOURCE_SUBDIR none)
FetchContent_MakeAvailable(arduinofake)
file(GLOB_RECURSE ARDUINOFAKE_SOURCES ${arduinofake_SOURCE_DIR}/src/*.cpp ${arduinofake_SOURCE_DIR}/src/*.c)

file(GLOB FW_PROMS CONFIGURE_DEPENDS ${FIRESTARTER_FW}/src/proms/*.cpp ${FIRESTARTER_FW}/src/proms/*.c)
add_executable(protocol_tests
  firestarter.cpp
  ${FW_PROMS}
  ${FIRESTARTER_FW}/src/boards/rurp_serial_utils.cpp
  ${FIRESTARTER_FW}/src/boards/rurp_serial_port_arduino.cpp
  ${FIRESTARTER_FW}/src/boards/rurp_revision_adc.cpp
  ${FIRESTARTER_FW}/src/command_decoder.c
  ${FIRESTARTER_FW}/src/operation_utils.cpp
  ${FIRESTARTER_FW}/src/eprom_operations.cpp
  ${FIRESTARTER_FW}/src/rurp_voltage_math.c
  ${FIRESTARTER_FW}/src/rurp_config_migrate.cpp
  ${ARDUINOFAKE_SOURCES})
target_include_directories(protocol_tests PRIVATE ${FIRESTARTER_FW}/include ${arduinofake_SOURCE_DIR}/src)
# The options of the native build of the firmware.
target_compile_definitions(protocol_tests PRIVATE RURP_HAS_VPP_DAC=0 RURP_BOARD_NAME="native"
  EPROM_PROGRAM_GROUP=8 MONITOR_SPEED=250000 HARDWARE_REVISION DEV_TOOLS=1)
target_compile_options(protocol_tests PRIVATE -w)
target_link_libraries(protocol_tests PRIVATE protocol_suite shields)
set_target_properties(protocol_tests PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})
