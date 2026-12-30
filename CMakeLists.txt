cmake_minimum_required(VERSION 3.20)
project(firestarter_protocol_tests CXX C)

set(FIRESTARTER_FW "" CACHE PATH "The checkout of henols/firestarter_fw to test (empty: self-tests only)")

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_EXTENSIONS ON)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE RelWithDebInfo)
endif()

include(FetchContent)

add_library(socket STATIC socket/socket.cpp)
target_include_directories(socket PUBLIC ${PROJECT_SOURCE_DIR})
target_compile_options(socket PRIVATE -Wall -Wextra)

add_library(shields STATIC shields/rurp_board.cpp)
target_link_libraries(shields PUBLIC socket)
target_compile_options(shields PRIVATE -Wall -Wextra)

# The protocol tests, with no programmer. An adapter adds one.
add_library(protocol_suite OBJECT
  harness/runner.cpp harness/operations.cpp
  protocols/page_flash.cpp protocols/nor_flash.cpp protocols/eprom.cpp protocols/eeprom_28c.cpp
  protocols/intel_flash.cpp protocols/sram.cpp)
target_link_libraries(protocol_suite PUBLIC socket)
target_compile_options(protocol_suite PRIVATE -Wall -Wno-reorder)

# ---- The self-tests: the models, the shields and the socket, no firmware ----
FetchContent_Declare(unity
  GIT_REPOSITORY https://github.com/ThrowTheSwitch/Unity.git
  GIT_TAG v2.6.1)
FetchContent_MakeAvailable(unity)

file(GLOB SELFTEST_SOURCES CONFIGURE_DEPENDS selftest/*.cpp)
add_executable(selftest ${SELFTEST_SOURCES})
target_link_libraries(selftest PRIVATE shields unity)
target_compile_options(selftest PRIVATE -Wall -Wno-reorder)
enable_testing()
add_test(NAME selftest COMMAND selftest)

# ---- The bench adapter: the suite with no firmware and no RURP shield ------
add_executable(bench_tests adapters/bench/bench.cpp)
target_link_libraries(bench_tests PRIVATE protocol_suite)

# ---- The Firestarter adapter: the real handlers of a firmware checkout -----
if(FIRESTARTER_FW)
  add_subdirectory(adapters/firestarter)
endif()
