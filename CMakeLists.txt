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

# TAMPER command (demo backdoor, see TRD D-17). Turn OFF for the release build:
#   cmake -S . -B build-release -DCMAKE_BUILD_TYPE=Release -DCHRONODB_DEMO_TOOLS=OFF
option(CHRONODB_DEMO_TOOLS "Enable the TAMPER demo command" ON)

add_library(chronodb_core STATIC
  # core data structures
  src/Merkle.cpp
  src/NodePool.cpp
  src/PointerSet.cpp
  src/PersistentAVL.cpp
  src/Diff.cpp
  src/Clock.cpp
  src/VersionTable.cpp
  src/HashTable.cpp
  src/ChangeLog.cpp
  src/TransactionManager.cpp
  src/UndoRedo.cpp
  # insight layer
  src/TreePrinter.cpp
  src/Exporter.cpp
  src/HashViz.cpp
  # facade + interface layer
  src/ChronoDB.cpp
  src/Suggest.cpp
  src/CommandParser.cpp
  src/ConsoleUI.cpp
  src/ConsoleApp.cpp
)
target_include_directories(chronodb_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
if(CHRONODB_DEMO_TOOLS)
  target_compile_definitions(chronodb_core PUBLIC CHRONODB_DEMO_TOOLS)
endif()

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

# ---------------------------------------------------------------------------------------------------------------------
# Desktop GUI (GUI-02). Dear ImGui + GLFW are downloaded once by FetchContent; only OUR sources get our warning flags.
#   cmake -S . -B build-console -DCHRONODB_GUI=OFF   builds the console, tests and benchmark without the GUI.
option(CHRONODB_GUI "Build the desktop GUI (Dear ImGui + GLFW + OpenGL)" ON)
if(CHRONODB_GUI)
  include(FetchContent)
  set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
  set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
  set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
  set(GLFW_INSTALL OFF CACHE BOOL "" FORCE)
  FetchContent_Declare(glfw GIT_REPOSITORY https://github.com/glfw/glfw.git GIT_TAG 3.4 GIT_SHALLOW TRUE)
  FetchContent_Declare(imgui GIT_REPOSITORY https://github.com/ocornut/imgui.git GIT_TAG v1.91.5 GIT_SHALLOW TRUE)
  FetchContent_MakeAvailable(glfw imgui)
  find_package(OpenGL REQUIRED)

  add_library(imgui STATIC
    ${imgui_SOURCE_DIR}/imgui.cpp
    ${imgui_SOURCE_DIR}/imgui_draw.cpp
    ${imgui_SOURCE_DIR}/imgui_tables.cpp
    ${imgui_SOURCE_DIR}/imgui_widgets.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_glfw.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_opengl3.cpp
  )
  # SYSTEM: warnings inside library headers are not ours to fix.
  target_include_directories(imgui SYSTEM PUBLIC ${imgui_SOURCE_DIR} ${imgui_SOURCE_DIR}/backends)
  target_link_libraries(imgui PUBLIC glfw OpenGL::GL)
  if(APPLE)
    target_compile_definitions(imgui PUBLIC GL_SILENCE_DEPRECATION)
  endif()
  if(MSVC)
    target_compile_options(imgui PRIVATE /w)
    target_compile_options(glfw PRIVATE /w)
  else()
    target_compile_options(imgui PRIVATE -w)
    target_compile_options(glfw PRIVATE -w)
  endif()

  file(GLOB CHRONODB_GUI_SOURCES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/gui/src/*.cpp)
  add_executable(chronodb_gui ${CHRONODB_GUI_SOURCES})
  target_include_directories(chronodb_gui PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/gui/include)
  target_link_libraries(chronodb_gui PRIVATE chronodb_core imgui)
  target_compile_definitions(chronodb_gui PRIVATE CHRONODB_GUI_ASSETS="${CMAKE_CURRENT_SOURCE_DIR}/gui/assets")
endif()
