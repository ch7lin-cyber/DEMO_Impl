find_package(Corner REQUIRED)

add_library(DL_DEMO_FRC_Impl STATIC "")

# 專案/目標層級（若要全專案套用，也可改用 add_compile_options）
if(HAS_C_NO_GNU_UNIQUE)
    target_compile_options(DL_DEMO_FRC_Impl PRIVATE "$<$<COMPILE_LANGUAGE:C>:-fno-gnu-unique>")
endif()
if(HAS_CXX_NO_GNU_UNIQUE)
    target_compile_options(DL_DEMO_FRC_Impl PRIVATE "$<$<COMPILE_LANGUAGE:CXX>:-fno-gnu-unique>")
endif()


if(WIN32)
        target_link_libraries(DL_DEMO_FRC_Impl
                PUBLIC
                $<BUILD_INTERFACE:Corner::corner>

        )
else()
        target_link_libraries(DL_DEMO_FRC_Impl
                PUBLIC
                $<BUILD_INTERFACE:Corner::corner>

#2026/05/07 del ch
 #               newlib
        )
endif()


set(CK_ARCHIVES "${PROJECT_SOURCE_DIR}/include/cklib/lib/libck.a" "${PROJECT_SOURCE_DIR}/include/cklib/lib/libck_interface.a")
foreach(archive IN LISTS CK_ARCHIVES)
    if(NOT EXISTS "${archive}")
        message(FATAL_ERROR "Missing CK archive: ${archive}")
    endif()
    file(SIZE "${archive}" archive_size)
    if(archive_size LESS 8)
        message(FATAL_ERROR "Replace placeholder CK archive: ${archive}")
    endif()
endforeach()
set_property(TARGET DL_DEMO_FRC_Impl APPEND PROPERTY LINK_DEPENDS "${CK_ARCHIVES}")
add_custom_command(TARGET DL_DEMO_FRC_Impl POST_BUILD
    COMMAND ${CMAKE_COMMAND} "-DAR=${CMAKE_AR}" "-DOUTPUT=$<TARGET_FILE:DL_DEMO_FRC_Impl>"
        "-DCK1=${PROJECT_SOURCE_DIR}/include/cklib/lib/libck.a"
        "-DCK2=${PROJECT_SOURCE_DIR}/include/cklib/lib/libck_interface.a"
        -P "${PROJECT_SOURCE_DIR}/cmake/MergeArchives.cmake"
    VERBATIM)
target_sources(DL_DEMO_FRC_Impl
        PRIVATE
        DL_DEMO_FRC_Impl.cpp
)

target_include_directories(DL_DEMO_FRC_Impl
        PRIVATE
        ${PROJECT_SOURCE_DIR}/include
        ${PROJECT_SOURCE_DIR}/include/cklib/inc
)
if(WIN32)
        target_compile_options(DL_DEMO_FRC_Impl
                PRIVATE
                -fPIC
        )
else()
        target_compile_options(DL_DEMO_FRC_Impl
                PRIVATE
                -fPIC
#2026/05/07 del ch
#               -mcpu=cortex-r52
        )
endif()

# ------------------------------- install script -------------------------------
# 20250728 add ch
# install DL lib to bin
install(
        DIRECTORY "${CMAKE_CURRENT_LIST_DIR}/../library/"
        DESTINATION "${CMAKE_CURRENT_LIST_DIR}/../bin/"
)

set(INSTALL_TARGET DL_DEMO_FRC_Impl)

target_include_directories(${INSTALL_TARGET}
        INTERFACE
        $<INSTALL_INTERFACE:${INSTALL_TARGET}/include>
)

# Configuration
# Used by cmake to find_package(xxx)
set(PROJECT_CONFIG "${CMAKE_CURRENT_BINARY_DIR}/${INSTALL_TARGET}-config.cmake")

# Library version control
set(VERSION_CONFIG "${CMAKE_CURRENT_BINARY_DIR}/${INSTALL_TARGET}-config-version.cmake")

# Include module with function 'write_basic_package_version_file'
# Configure 'xxxConfigVersion.cmake'
include(CMakePackageConfigHelpers)
write_basic_package_version_file(${VERSION_CONFIG}
        VERSION ${PROJECT_VERSION}
        COMPATIBILITY SameMajorVersion)

# Configure 'xxxConfig.cmake'
configure_package_config_file(${INSTALL_TARGET}-config.cmake.in ${PROJECT_CONFIG}
        INSTALL_DESTINATION ${INSTALL_TARGET}/share/${INSTALL_TARGET})

# Targets:
# * <prefix>/lib/libxxx.so
# * header location after install: <prefix>/include/xxx.h
# * headers can be included by C++ code `#include <xxx.h>`
install(TARGETS ${INSTALL_TARGET}
        EXPORT ${INSTALL_TARGET}-targets
        LIBRARY DESTINATION ${INSTALL_TARGET}/lib
        ARCHIVE DESTINATION ${INSTALL_TARGET}/lib
        RUNTIME DESTINATION ${INSTALL_TARGET}/bin
)

# Headers:
# * include/xxx.h -> <prefix>/include/xxx.h
install(
        DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/../include/"
        DESTINATION "${INSTALL_TARGET}/include"
        FILES_MATCHING PATTERN "*.h"
)

# Config
# * <prefix>/lib/cmake/xxx/xxxConfig.cmake
# * <prefix>/lib/cmake/xxx/xxxConfigVersion.cmake
install(FILES ${PROJECT_CONFIG} ${VERSION_CONFIG}
        DESTINATION ${INSTALL_TARGET}/share/${INSTALL_TARGET})

# Config
# * <prefix>/lib/cmake/xxx/xxxTargets.cmake
install(EXPORT ${INSTALL_TARGET}-targets
        DESTINATION ${INSTALL_TARGET}/share/${INSTALL_TARGET})

#2026/05/07 del ch
#install(FILES ${CMAKE_CURRENT_LIST_DIR}/../extern/newlib/libout.a DESTINATION ${INSTALL_TARGET}/lib)

# 20250728 add ch
install(
        DIRECTORY "${CMAKE_INSTALL_PREFIX}/${INSTALL_TARGET}"
        DESTINATION "${CMAKE_CURRENT_LIST_DIR}/../bin/DL_SSM_CTRL_FRC_LIB/content/bin/packages/${TOOLCHAIN}"
)
