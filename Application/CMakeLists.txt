cmake_minimum_required(VERSION 3.22)
# Enable CMake support for ASM and C languages
enable_language(C ASM)

#include directories of App
set(App_Include_Dirs
    ${CMAKE_CURRENT_SOURCE_DIR}/App/Inc
    ${CMAKE_CURRENT_SOURCE_DIR}/Tickless_CTRL/Inc
    ${CMAKE_CURRENT_SOURCE_DIR}/GPIO_Driver/Inc
)

#Source files of App
set(App_Sources_Files
    ${CMAKE_CURRENT_SOURCE_DIR}/App/Src/App.c
    ${CMAKE_CURRENT_SOURCE_DIR}/Tickless_CTRL/Src/freertos_tickless_ctrl.c
    ${CMAKE_CURRENT_SOURCE_DIR}/GPIO_Driver/Src/driver_gpio.c
)

# Add sources to executable
target_sources(${CMAKE_PROJECT_NAME} PRIVATE
    # Add user sources here
    ${App_Sources_Files}
)

# Add include paths
target_include_directories(${CMAKE_PROJECT_NAME} PRIVATE
    # Add user defined include paths
    ${App_Include_Dirs}
)
