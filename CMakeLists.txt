cmake_minimum_required(VERSION 3.19)
project(SecureBrowser)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED True)

# Match CEF's static runtime library requirement (/MT instead of /MD)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

# Set up CEF
# We assume CEF binary distribution is extracted to a folder named "cef"
# inside the project directory.
set(CEF_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/cef" CACHE PATH "Path to CEF binary distribution")
set(CMAKE_MODULE_PATH ${CMAKE_MODULE_PATH} "${CEF_ROOT}/cmake")

# Find CEF
find_package(CEF REQUIRED)

# Add the CEF wrapper library
add_subdirectory(${CEF_ROOT}/libcef_dll)

# Add the source files
set(SOURCES
  src/main.cpp
  src/SecureBrowserApp.cpp
  src/SecureBrowserApp.h
  src/SecureBrowserClient.cpp
  src/SecureBrowserClient.h
  src/SecureRequestHandler.cpp
  src/SecureRequestHandler.h
  src/SecurityFilter.cpp
  src/SecurityFilter.h
)

# Create the executable
add_executable(${PROJECT_NAME} ${SOURCES})

# Add definitions
target_compile_definitions(${PROJECT_NAME} PRIVATE ${CEF_COMPILER_DEFINES})

# Add include directories
target_include_directories(${PROJECT_NAME} PRIVATE ${CEF_ROOT})

# Link CEF libraries
target_link_libraries(${PROJECT_NAME} PRIVATE 
    libcef_dll_wrapper 
    "$<$<CONFIG:Debug>:${CEF_ROOT}/Debug/libcef.lib>$<$<CONFIG:Release>:${CEF_ROOT}/Release/libcef.lib>"
    ${CEF_STANDARD_LIBS})

# On Windows, copy the CEF binaries and resources to the output directory
if(WIN32)
    add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${CEF_ROOT}/Release"
            "$<TARGET_FILE_DIR:${PROJECT_NAME}>"
        COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${CEF_ROOT}/Resources"
            "$<TARGET_FILE_DIR:${PROJECT_NAME}>"
        COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${CMAKE_CURRENT_SOURCE_DIR}/ui"
            "$<TARGET_FILE_DIR:${PROJECT_NAME}>/ui"
    )
endif()
