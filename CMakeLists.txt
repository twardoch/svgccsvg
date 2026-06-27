# this_file: CMakeLists.txt
cmake_minimum_required(VERSION 3.16)

project(svgccsvg VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(PkgConfig REQUIRED)
pkg_check_modules(LIBRSVG REQUIRED IMPORTED_TARGET librsvg-2.0)
pkg_check_modules(CAIRO REQUIRED IMPORTED_TARGET cairo)

add_executable(svgccsvg src/svgccsvg.cpp)
target_link_libraries(svgccsvg PRIVATE PkgConfig::LIBRSVG PkgConfig::CAIRO)

enable_testing()
add_test(NAME smoke COMMAND bash ${CMAKE_CURRENT_SOURCE_DIR}/tests/run_smoke.sh $<TARGET_FILE:svgccsvg>)

install(TARGETS svgccsvg RUNTIME DESTINATION bin)
