cmake_minimum_required(VERSION 3.15)
project(HTTPServer C)

# Set C standard
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

# Output directories
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)

# Platform-specific libmicrohttpd detection
if(WIN32)
    # Windows: Use vcpkg
    if(NOT DEFINED CMAKE_TOOLCHAIN_FILE)
        if(DEFINED ENV{VCPKG_ROOT})
            set(CMAKE_TOOLCHAIN_FILE "$ENV{VCPKG_ROOT}/scripts/buildsystems/vcpkg.cmake"
                CACHE STRING "Vcpkg toolchain file")
        else()
            message(WARNING "VCPKG_ROOT environment variable not set. Assuming vcpkg toolchain is already configured.")
        endif()
    endif()
    
    # Try to find libmicrohttpd via vcpkg
    find_package(unofficial-libmicrohttpd CONFIG QUIET)
    
    if(unofficial-libmicrohttpd_FOUND)
        set(MICROHTTPD_FOUND TRUE)
        set(MICROHTTPD_LIBRARIES unofficial::libmicrohttpd::libmicrohttpd)
        message(STATUS "Found libmicrohttpd via vcpkg")
    else()
        message(FATAL_ERROR "libmicrohttpd not found. Please install via vcpkg: vcpkg install libmicrohttpd")
    endif()
    
elseif(UNIX)
    # Linux/macOS: Use pkg-config
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(MICROHTTPD REQUIRED libmicrohttpd)
    
    if(MICROHTTPD_FOUND)
        message(STATUS "Found libmicrohttpd via pkg-config")
        if(APPLE)
            message(STATUS "  macOS/Homebrew installation detected")
        else()
            message(STATUS "  Linux installation detected")
        endif()
    endif()
else()
    message(FATAL_ERROR "Unsupported platform")
endif()

# Include directories
include_directories(${CMAKE_SOURCE_DIR}/include)

# Source files
set(SOURCES
    src/main.c
    src/http_server.c
)

# Header files (for IDE support)
set(HEADERS
    include/http_server.h
)

# Create executable
add_executable(${PROJECT_NAME} ${SOURCES} ${HEADERS})

# Link libraries - platform specific
if(WIN32)
    # Windows: vcpkg provides imported target
    target_link_libraries(${PROJECT_NAME} PRIVATE ${MICROHTTPD_LIBRARIES})
elseif(UNIX)
    # Linux/macOS: pkg-config provides variables
    target_link_directories(${PROJECT_NAME} PRIVATE ${MICROHTTPD_LIBRARY_DIRS})
    target_link_libraries(${PROJECT_NAME} PRIVATE ${MICROHTTPD_LIBRARIES})
    target_include_directories(${PROJECT_NAME} PRIVATE ${MICROHTTPD_INCLUDE_DIRS})
    target_compile_options(${PROJECT_NAME} PRIVATE ${MICROHTTPD_CFLAGS_OTHER})
endif()

# Platform-specific settings
if(WIN32)
    # Windows-specific settings
    target_compile_definitions(${PROJECT_NAME} PRIVATE _CRT_SECURE_NO_WARNINGS)
    
    # Link Winsock2 for network functions
    target_link_libraries(${PROJECT_NAME} PRIVATE ws2_32)
    
    # Set subsystem to console
    set_target_properties(${PROJECT_NAME} PROPERTIES
        WIN32_EXECUTABLE FALSE
    )
elseif(UNIX)
    # Unix-like systems (Linux, macOS)
    target_link_libraries(${PROJECT_NAME} PRIVATE pthread)
    
    # Add math library on Linux
    if(NOT APPLE)
        target_link_libraries(${PROJECT_NAME} PRIVATE m)
    endif()
endif()

# Compiler warnings
if(MSVC)
    target_compile_options(${PROJECT_NAME} PRIVATE /W4)
else()
    target_compile_options(${PROJECT_NAME} PRIVATE -Wall -Wextra -Wpedantic)
endif()

# Installation rules
install(TARGETS ${PROJECT_NAME}
    RUNTIME DESTINATION bin
    LIBRARY DESTINATION lib
    ARCHIVE DESTINATION lib
)

# Print configuration information
message(STATUS "========================================")
message(STATUS "Project: ${PROJECT_NAME}")
message(STATUS "C Standard: ${CMAKE_C_STANDARD}")
message(STATUS "Build Type: ${CMAKE_BUILD_TYPE}")
if(WIN32)
    message(STATUS "Platform: Windows")
    message(STATUS "Package Manager: vcpkg")
elseif(APPLE)
    message(STATUS "Platform: macOS")
    message(STATUS "Package Manager: Homebrew/pkg-config")
elseif(UNIX)
    message(STATUS "Platform: Linux")
    message(STATUS "Package Manager: System/pkg-config")
endif()
message(STATUS "========================================")