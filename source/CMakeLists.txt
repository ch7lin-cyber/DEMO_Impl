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
# V04.2a: merge a real PIC static FMU archive, not an ELF shared object.
set(FMU_STATIC_ARCHIVE "${PROJECT_SOURCE_DIR}/include/inc_fmu/lib/libvirtualExtruderPinnFMU_fmi2.a" CACHE FILEPATH "AArch64 PIC FMU static archive")
if(NOT EXISTS "${FMU_STATIC_ARCHIVE}")
    message(FATAL_ERROR "Missing FMU static archive: ${FMU_STATIC_ARCHIVE}")
endif()
file(READ "${FMU_STATIC_ARCHIVE}" FMU_ARCHIVE_MAGIC LIMIT 8 HEX)
if(NOT FMU_ARCHIVE_MAGIC STREQUAL "213c617263683e0a")
    message(FATAL_ERROR "FMU_STATIC_ARCHIVE must be a regular AR archive, not a shared object or placeholder")
endif()
target_include_directories(DL_DEMO_FMU_Impl PRIVATE "${PROJECT_SOURCE_DIR}/include/inc_fmu")
set_property(TARGET DL_DEMO_FMU_Impl APPEND PROPERTY LINK_DEPENDS "${FMU_STATIC_ARCHIVE}")
# Generate a source dependency so archive changes trigger rebuilding the wrapper.
set_property(SOURCE DL_DEMO_FMU_Impl.cpp APPEND PROPERTY OBJECT_DEPENDS "${FMU_STATIC_ARCHIVE}")
add_custom_command(TARGET DL_DEMO_FMU_Impl POST_BUILD
    COMMAND ${CMAKE_COMMAND} "-DAR=${CMAKE_AR}"
        "-DOUTPUT=$<TARGET_FILE:DL_DEMO_FMU_Impl>"
        "-DFMU=${FMU_STATIC_ARCHIVE}"
        -P "${PROJECT_SOURCE_DIR}/cmake/MergeFmuArchive.cmake"
    VERBATIM)

include(CMakePackageConfigHelpers)
set(pkg DL_DEMO_FMU_Impl)
set(config_dir "${pkg}/share/${pkg}")
configure_package_config_file("${pkg}-config.cmake.in"
    "${CMAKE_CURRENT_BINARY_DIR}/${pkg}Config.cmake" INSTALL_DESTINATION "${config_dir}")
write_basic_package_version_file("${CMAKE_CURRENT_BINARY_DIR}/${pkg}ConfigVersion.cmake"
    VERSION ${PROJECT_VERSION} COMPATIBILITY SameMajorVersion)
install(DIRECTORY "${PROJECT_SOURCE_DIR}/library/" DESTINATION "${PROJECT_SOURCE_DIR}/bin")
install(TARGETS ${pkg} EXPORT ${pkg}-targets ARCHIVE DESTINATION "${pkg}/lib")
install(FILES "${PROJECT_SOURCE_DIR}/include/DL_DEMO_FMU_Impl.h" DESTINATION "${pkg}/include")
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/${pkg}Config.cmake"
    "${CMAKE_CURRENT_BINARY_DIR}/${pkg}ConfigVersion.cmake" DESTINATION "${config_dir}")
install(EXPORT ${pkg}-targets DESTINATION "${config_dir}")

install(DIRECTORY "${CMAKE_INSTALL_PREFIX}/${pkg}"
    DESTINATION "${PROJECT_SOURCE_DIR}/bin/DL_SSM_CTRL_FMU_LIB/content/bin/packages/${TOOLCHAIN}")
