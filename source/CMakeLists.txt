find_package(Corner REQUIRED)
add_library(DL_DEMO_FMU_Impl STATIC DL_DEMO_FMU_Impl.cpp)

# 專案/目標層級（若要全專案套用，也可改用 add_compile_options）
if(HAS_C_NO_GNU_UNIQUE)
    target_compile_options(DL_DEMO_FMU_Impl PRIVATE "$<$<COMPILE_LANGUAGE:C>:-fno-gnu-unique>")
endif()
if(HAS_CXX_NO_GNU_UNIQUE)
    target_compile_options(DL_DEMO_FMU_Impl PRIVATE "$<$<COMPILE_LANGUAGE:CXX>:-fno-gnu-unique>")
endif()

target_include_directories(DL_DEMO_FMU_Impl PRIVATE
    "${PROJECT_SOURCE_DIR}/include")
target_include_directories(DL_DEMO_FMU_Impl INTERFACE
    $<INSTALL_INTERFACE:DL_DEMO_FMU_Impl/include>)
target_compile_options(DL_DEMO_FMU_Impl PRIVATE -fPIC)
target_link_libraries(DL_DEMO_FMU_Impl PUBLIC $<BUILD_INTERFACE:Corner::corner>)
# V04.2b: link the original AArch64 shared FMU, without archive merging.
set(FMU_SHARED_LIBRARY
    "${PROJECT_SOURCE_DIR}/include/inc_fmu/virtualExtruderPinnFMU/binaries/linux64/virtualExtruderPinnFMU_fmi2.so"
    CACHE FILEPATH "AArch64 FMI 2.0 shared library")
if(NOT EXISTS "${FMU_SHARED_LIBRARY}")
    message(FATAL_ERROR "Missing FMU shared library: ${FMU_SHARED_LIBRARY}")
endif()
file(SIZE "${FMU_SHARED_LIBRARY}" FMU_SIZE)
file(READ "${FMU_SHARED_LIBRARY}" FMU_ELF_HEADER LIMIT 20 HEX)
string(LENGTH "${FMU_ELF_HEADER}" FMU_HEADER_LENGTH)
if(FMU_SIZE LESS 64 OR FMU_HEADER_LENGTH LESS 40)
    message(FATAL_ERROR "Invalid FMU ELF or placeholder: ${FMU_SHARED_LIBRARY}")
endif()
string(SUBSTRING "${FMU_ELF_HEADER}" 0 14 FMU_IDENT)
string(SUBSTRING "${FMU_ELF_HEADER}" 32 8 FMU_TYPE_MACHINE)
if(NOT FMU_IDENT STREQUAL "7f454c46020101" OR NOT FMU_TYPE_MACHINE STREQUAL "0300b700")
    message(FATAL_ERROR "FMU must be ELF64 little-endian AArch64 ET_DYN")
endif()
add_library(DL_DEMO_FMU_Impl::FMU_Core SHARED IMPORTED GLOBAL)
set_target_properties(DL_DEMO_FMU_Impl::FMU_Core PROPERTIES
    IMPORTED_LOCATION "${FMU_SHARED_LIBRARY}"
    IMPORTED_SONAME "virtualExtruderPinnFMU_fmi2.so")
target_include_directories(DL_DEMO_FMU_Impl PRIVATE "${PROJECT_SOURCE_DIR}/include/inc_fmu")
target_link_libraries(DL_DEMO_FMU_Impl PUBLIC DL_DEMO_FMU_Impl::FMU_Core)

include(CMakePackageConfigHelpers)
set(pkg DL_DEMO_FMU_Impl)
set(config_dir "${pkg}/share/${pkg}")
configure_package_config_file("${pkg}-config.cmake.in"
    "${CMAKE_CURRENT_BINARY_DIR}/${pkg}Config.cmake" INSTALL_DESTINATION "${config_dir}")
write_basic_package_version_file("${CMAKE_CURRENT_BINARY_DIR}/${pkg}ConfigVersion.cmake"
    VERSION ${PROJECT_VERSION} COMPATIBILITY SameMajorVersion)
install(DIRECTORY "${PROJECT_SOURCE_DIR}/library/" DESTINATION "${PROJECT_SOURCE_DIR}/bin")
install(TARGETS ${pkg} EXPORT ${pkg}-targets ARCHIVE DESTINATION "${pkg}/lib")
install(FILES "${FMU_SHARED_LIBRARY}" DESTINATION "${pkg}/lib"
    RENAME "virtualExtruderPinnFMU_fmi2.so")
install(FILES "${PROJECT_SOURCE_DIR}/include/DL_DEMO_FMU_Impl.h" DESTINATION "${pkg}/include")
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/${pkg}Config.cmake"
    "${CMAKE_CURRENT_BINARY_DIR}/${pkg}ConfigVersion.cmake" DESTINATION "${config_dir}")
install(EXPORT ${pkg}-targets DESTINATION "${config_dir}")

install(DIRECTORY "${CMAKE_INSTALL_PREFIX}/${pkg}"
    DESTINATION "${PROJECT_SOURCE_DIR}/bin/DL_SSM_CTRL_FMU_LIB/content/bin/packages/${TOOLCHAIN}")
