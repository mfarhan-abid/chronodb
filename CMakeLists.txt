cmake_minimum_required(VERSION 3.16)
project(ChronoDB VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Debug CACHE STRING "Build type" FORCE)
endif()

if(MSVC)
  add_compile_options(/W4 /permissive- /utf-8)
else()
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# Windows + MinGW: link the C++ runtime statically so chronodb.exe runs outside the MSYS2 shell
if(MINGW)
  add_link_options(-static)
endif()

# Optional AddressSanitizer (macOS / Linux only):  cmake -B build-asan -DCHRONODB_ASAN=ON
option(CHRONODB_ASAN "Build with AddressSanitizer + UBSan" OFF)
if(CHRONODB_ASAN AND NOT MSVC)
  add_compile_options(-fsanitize=address,undefined -fno-omit-frame-pointer)
  add_link_options(-fsanitize=address,undefined)
endif()

add_library(chronodb_core STATIC
  src/NodePool.cpp
  src/PersistentAVL.cpp
  src/Diff.cpp
  src/VersionTable.cpp
  src/HashTable.cpp
  src/ChangeLog.cpp
  src/TransactionManager.cpp
  src/ChronoDB.cpp
  src/CommandParser.cpp
)
target_include_directories(chronodb_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)

add_executable(chronodb src/main.cpp)
target_link_libraries(chronodb PRIVATE chronodb_core)

file(GLOB CHRONODB_TEST_SOURCES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/tests/*.cpp)
add_executable(chronodb_tests ${CHRONODB_TEST_SOURCES})
target_link_libraries(chronodb_tests PRIVATE chronodb_core)
target_include_directories(chronodb_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/tests)

add_executable(chronodb_bench bench/benchmark.cpp)
target_link_libraries(chronodb_bench PRIVATE chronodb_core)

enable_testing()
add_test(NAME chronodb_tests COMMAND chronodb_tests WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})
