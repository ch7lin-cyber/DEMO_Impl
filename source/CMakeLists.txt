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
    "${PROJECT_SOURCE_DIR}/include" "${PROJECT_SOURCE_DIR}/include/inc_fmu")
target_include_directories(DL_DEMO_FMU_Impl INTERFACE
    $<INSTALL_INTERFACE:DL_DEMO_FMU_Impl/include>)
target_compile_definitions(DL_DEMO_FMU_Impl PRIVATE FMU_DEFAULT_ROOT="${FMU_DEFAULT_ROOT}")
target_compile_options(DL_DEMO_FMU_Impl PRIVATE -fPIC)
target_link_libraries(DL_DEMO_FMU_Impl PUBLIC $<BUILD_INTERFACE:Corner::corner> ${CMAKE_DL_LIBS})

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

# The FMU is a runtime ZIP asset, not a static link input.
# Keep the original FMU in the installed package for target deployment.
install(FILES "${PROJECT_SOURCE_DIR}/include/inc_fmu/virtualExtruderPinnFMU.fmu"
    DESTINATION "${pkg}/fmu")
install(DIRECTORY "${CMAKE_INSTALL_PREFIX}/${pkg}"
    DESTINATION "${PROJECT_SOURCE_DIR}/bin/DL_SSM_CTRL_FMU_LIB/content/bin/packages/${TOOLCHAIN}")
