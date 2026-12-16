add_library(cklib INTERFACE)
if(DEMO_MODERN_API)
  target_link_libraries(cklib INTERFACE
    "$<BUILD_INTERFACE:${CMAKE_CURRENT_LIST_DIR}/lib/libck.a>"
    "$<BUILD_INTERFACE:${CMAKE_CURRENT_LIST_DIR}/lib/libck_interface.a>"
    "$<INSTALL_INTERFACE:DL_DEMO_FMU_Impl/include/cklib/lib/libck.a>"
    "$<INSTALL_INTERFACE:DL_DEMO_FMU_Impl/include/cklib/lib/libck_interface.a>")
else()
  target_link_libraries(cklib INTERFACE
    "$<BUILD_INTERFACE:${CMAKE_CURRENT_LIST_DIR}/lib/libcklib_20260811.a>"
    "$<INSTALL_INTERFACE:DL_DEMO_FMU_Impl/include/cklib/lib/libcklib_20260811.a>")
endif()
install(TARGETS cklib EXPORT DL_DEMO_FMU_Impl-targets)
