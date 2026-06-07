cmake_minimum_required(VERSION 3.10)
project(checkers_engine C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

add_link_options(-Wl,-z,max-page-size=16384)
add_link_options(-Wl,-z,common-page-size=16384)

set(NATIVE_ROOT "${CMAKE_CURRENT_LIST_DIR}/../../../native")

add_library(
  checkers_engine
  SHARED
  ${NATIVE_ROOT}/src/framework/engine.c
  ${NATIVE_ROOT}/src/framework/uci.c
  ${NATIVE_ROOT}/src/framework/ffi.c
  ${NATIVE_ROOT}/src/framework/util.c
  ${NATIVE_ROOT}/src/play/play.c
  ${NATIVE_ROOT}/src/search/search.c
)

target_include_directories(checkers_engine
  PRIVATE
    ${NATIVE_ROOT}/include
    ${NATIVE_ROOT}/src/framework
)

if(NOT CMAKE_BUILD_TYPE STREQUAL "Debug")
  target_compile_options(checkers_engine PRIVATE -O3 -DNDEBUG)
endif()
