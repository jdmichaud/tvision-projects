function(tv_app_add_generic appName)
    file(GLOB APP_SRC "${CMAKE_CURRENT_SOURCE_DIR}/*.c")
    if(APP_SRC)
        add_executable(${appName} ${APP_SRC})
        target_link_libraries(${appName} PRIVATE tvision-c)
        target_include_directories(${appName} PRIVATE
            "${CMAKE_CURRENT_SOURCE_DIR}"
        )
    endif()
endfunction()

# hello is at the project root
add_executable(hello "${PROJECT_SOURCE_DIR}/hello.c")
target_link_libraries(hello PRIVATE tvision-c)

add_subdirectory(tvdemo)
add_subdirectory(tvedit)
add_subdirectory(tvdir)
add_subdirectory(tvforms)
add_subdirectory(tvhc)
add_subdirectory(mmenu)
add_subdirectory(palette)
add_subdirectory(avscolor)
