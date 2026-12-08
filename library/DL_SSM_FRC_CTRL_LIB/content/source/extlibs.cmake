# you can import external library here
# ex : 
# if(NOT TARGET MY_LIB)
#	find_package(MY_LIB REQUIRED)
# endif()    
# target_link_libraries(${TARGET} PUBLIC MY_LIB)

if(NOT TARGET DL_DEMO_FRC_Impl)
    find_package(DL_DEMO_FRC_Impl REQUIRED)
endif()   
target_link_libraries(${TARGET} PUBLIC DL_DEMO_FRC_Impl)
