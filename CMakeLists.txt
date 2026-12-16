
cmake_minimum_required(VERSION 3.17.1)

project(DL_DEMO_FMU_Impl VERSION 0.0.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED True)

set(CMAKE_PREFIX_PATH ${CMAKE_CURRENT_SOURCE_DIR}/packages/${TOOLCHAIN})
set(CMAKE_INSTALL_PREFIX ${CMAKE_CURRENT_SOURCE_DIR}/bin/packages/${TOOLCHAIN})

option(DEMO_MODERN_API "Build FRC and exciter FBs instead of legacy FBs" OFF)
add_subdirectory(include/cklib)
add_subdirectory(source)
