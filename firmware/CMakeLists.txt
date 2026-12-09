# Host build of the Aero Mouse logic core: aero_sim (L0) and unit tests.
# The glove firmware itself is built with PlatformIO (platformio.ini).
#
#   cmake -S firmware -B build && cmake --build build
#   ctest --test-dir build
cmake_minimum_required(VERSION 3.16)
project(aero_mouse_host CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Put executables directly in build/ for every configuration, so
# ./build/aero_sim works with single- and multi-config generators alike.
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})
foreach(cfg Debug Release RelWithDebInfo MinSizeRel)
  string(TOUPPER ${cfg} CFG)
  set(CMAKE_RUNTIME_OUTPUT_DIRECTORY_${CFG} ${CMAKE_BINARY_DIR})
endforeach()

if(MSVC)
  add_compile_options(/W4 /D_CRT_SECURE_NO_WARNINGS)
else()
  add_compile_options(-Wall -Wextra)
endif()

add_library(aero_core STATIC
  src/core/aero_core.cpp
  src/core/battery_monitor.cpp
  src/core/haptic_map.cpp
  src/core/motion.cpp
)
target_include_directories(aero_core PUBLIC src)

add_executable(aero_sim sim/aero_sim.cpp)
target_link_libraries(aero_sim PRIVATE aero_core)

add_executable(core_tests host_tests/test_core.cpp)
target_link_libraries(core_tests PRIVATE aero_core)

enable_testing()
set(AERO_BIN ${CMAKE_BINARY_DIR})
set(AERO_SCENARIOS ${CMAKE_CURRENT_SOURCE_DIR}/../scenarios)
set(AERO_OUT ${CMAKE_CURRENT_SOURCE_DIR}/../out)
file(MAKE_DIRECTORY ${AERO_OUT})

# Plain add_test() form: config-independent, so `ctest --test-dir build`
# needs no -C flag with multi-config generators (Visual Studio).
add_test(core_tests ${AERO_BIN}/core_tests${CMAKE_EXECUTABLE_SUFFIX})

file(GLOB AERO_SCENARIO_FILES CONFIGURE_DEPENDS ${AERO_SCENARIOS}/*.json)
foreach(scn ${AERO_SCENARIO_FILES})
  get_filename_component(name ${scn} NAME_WE)
  add_test(scenario_${name} ${AERO_BIN}/aero_sim${CMAKE_EXECUTABLE_SUFFIX} ${scn}
           --out ${AERO_OUT}/${name}.csv)
endforeach()
