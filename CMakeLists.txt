cmake_minimum_required(VERSION 3.16)
project(webrelais VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Export compile_commands.json for IntelliSense (clangd / vscode)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)


message(CMAKE_PROJECT_NAME "='${CMAKE_PROJECT_NAME}'")
message(CMAKE_INSTALL_PREFIX " ='${CMAKE_INSTALL_PREFIX}'")
message(CMAKE_INSTALL_BINDIR " ='${CMAKE_INSTALL_BINDIR}'")
message(CMAKE_INSTALL_LIBDIR " ='${CMAKE_INSTALL_LIBDIR}'")
message(CMAKE_INSTALL_INCLUDEDIR " ='${CMAKE_INSTALL_INCLUDEDIR}'")
message(CMAKE_INSTALL_DATAROOTDIR " ='${CMAKE_INSTALL_DATAROOTDIR}'")
message(CMAKE_INSTALL_DATADIR " ='${CMAKE_INSTALL_DATADIR}'")
message(CMAKE_INSTALL_SYSCONFDIR " ='${CMAKE_INSTALL_SYSCONFDIR}'")
message(CMAKE_INSTALL_LOCALSTATEDIR " ='${CMAKE_INSTALL_LOCALSTATEDIR}'")
message(CMAKE_INSTALL_MANDIR " ='${CMAKE_INSTALL_MANDIR}'")
message(CMAKE_CURRENT_LIST_DIR " ='${CMAKE_CURRENT_LIST_DIR}'")
message(CMAKE_CURRENT_LIST_FILE " ='${CMAKE_CURRENT_LIST_FILE}'")
message(CMAKE_CURRENT_LIST_LINE " ='${CMAKE_CURRENT_LIST_LINE}'")

message(CMAKE_CURRENT_BINARY_DIR " ='${CMAKE_CURRENT_BINARY_DIR}'")
message(CMAKE_BINARY_DIR " ='${CMAKE_BINARY_DIR}'")

message(CMAKE_CURRENT_SOURCE_DIR " ='${CMAKE_CURRENT_SOURCE_DIR}'")
message(CMAKE_SOURCE_DIR " ='${CMAKE_SOURCE_DIR}'")

message(CMAKE_PROJECT_VERSION " ='${CMAKE_PROJECT_VERSION}'")
message(CMAKE_PROJECT_VERSION_MAJOR " ='${CMAKE_PROJECT_VERSION_MAJOR}'")
message(CMAKE_PROJECT_VERSION_MINOR " ='${CMAKE_PROJECT_VERSION_MINOR}'")
message(CMAKE_PROJECT_VERSION_PATCH " ='${CMAKE_PROJECT_VERSION_PATCH}'")
message(CMAKE_PROJECT_VERSION_TWEAK " ='${CMAKE_PROJECT_VERSION_TWEAK}'")
message(CMAKE_PROJECT_VERSION_SUFFIX " ='${CMAKE_PROJECT_VERSION_SUFFIX}'")

message(CMAKE_STAGING_PREFIX " ='${CMAKE_STAGING_PREFIX}'")
# Build type default
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Debug)
endif()

# Compiler flags
add_compile_options(
    -Wall
    -Wextra
    -Wpedantic
    $<$<CONFIG:Debug>:-g3>
    $<$<CONFIG:Debug>:-O0>
    $<$<CONFIG:Release>:-O2>
)

# ---------------------------------------------------------------------------
# pigpio – Third-Party Dependency (built from source via ExternalProject)
#
# pigpio does not use CMake; it ships a plain Makefile.
# ExternalProject_Add clones the repo and runs its Makefile, installing
# headers + libs into <build>/third_party/pigpio-install  (no sudo needed).
# ---------------------------------------------------------------------------
include(ExternalProject)
include(ProcessorCount)
include(FetchContent)

# ---------------------------------------------------------------------------
# cpp-httplib – header-only HTTP/HTTPS server library
# ---------------------------------------------------------------------------
FetchContent_Declare(
    httplib
    GIT_REPOSITORY https://github.com/yhirose/cpp-httplib.git
    GIT_TAG        v0.18.3
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(httplib)

set(PIGPIO_INSTALL_DIR "${CMAKE_BINARY_DIR}/third_party/pigpio-install")
# Convenience paths (available after pigpio_external is built)
set(PIGPIO_INCLUDE_DIR "${PIGPIO_INSTALL_DIR}/include")
set(PIGPIO_LIB_DIR     "${PIGPIO_INSTALL_DIR}/lib")

# Imported targets validate include dirs during configure/generate.
# Ensure these directories exist before pigpio is built.
file(MAKE_DIRECTORY "${PIGPIO_INCLUDE_DIR}")
file(MAKE_DIRECTORY "${PIGPIO_LIB_DIR}")

ProcessorCount(PIGPIO_BUILD_JOBS)
if(NOT PIGPIO_BUILD_JOBS)
    set(PIGPIO_BUILD_JOBS 1)
endif()

set(PIGPIO_CROSS_PREFIX "")
get_filename_component(PIGPIO_C_COMPILER_DIR "${CMAKE_C_COMPILER}" DIRECTORY)
get_filename_component(PIGPIO_C_COMPILER_NAME "${CMAKE_C_COMPILER}" NAME)
if(PIGPIO_C_COMPILER_NAME MATCHES "^(.*)gcc$")
    set(PIGPIO_CROSS_PREFIX "${PIGPIO_C_COMPILER_DIR}/${CMAKE_MATCH_1}")
endif()

ExternalProject_Add(pigpio_external
    GIT_REPOSITORY  https://github.com/joan2937/pigpio.git
    GIT_TAG         master
    GIT_SHALLOW     TRUE
    PREFIX          "${CMAKE_BINARY_DIR}/third_party/pigpio"

    # pigpio's Makefile accepts prefix via DESTDIR + hard-coded paths,
    # so we patch the install step to write into our local dir.
    CONFIGURE_COMMAND ""
    BUILD_COMMAND
        make -C <SOURCE_DIR> clean
        COMMAND make -j${PIGPIO_BUILD_JOBS} -C <SOURCE_DIR> lib CROSS_PREFIX=${PIGPIO_CROSS_PREFIX}
    INSTALL_COMMAND
        ${CMAKE_COMMAND} -E make_directory ${PIGPIO_INCLUDE_DIR}
        COMMAND ${CMAKE_COMMAND} -E make_directory ${PIGPIO_LIB_DIR}
        COMMAND ${CMAKE_COMMAND} -E copy <SOURCE_DIR>/pigpio.h ${PIGPIO_INCLUDE_DIR}/pigpio.h
        COMMAND ${CMAKE_COMMAND} -E copy <SOURCE_DIR>/libpigpio.so ${PIGPIO_LIB_DIR}/libpigpio.so
        COMMAND ${CMAKE_COMMAND} -E copy <SOURCE_DIR>/libpigpio.so.1 ${PIGPIO_LIB_DIR}/libpigpio.so.1

    BUILD_IN_SOURCE TRUE
    # Only re-build when CMake reconfigures (avoid rebuilding every time)
    BUILD_BYPRODUCTS
        "${PIGPIO_INSTALL_DIR}/lib/libpigpio.so"
        "${PIGPIO_INSTALL_DIR}/lib/libpigpio.so.1"
        "${PIGPIO_INSTALL_DIR}/include/pigpio.h"
)

# Create an IMPORTED target so we can link cleanly
add_library(pigpio::pigpio SHARED IMPORTED)
set_target_properties(pigpio::pigpio PROPERTIES
    IMPORTED_LOCATION         "${PIGPIO_LIB_DIR}/libpigpio.so"
    INTERFACE_INCLUDE_DIRECTORIES "${PIGPIO_INCLUDE_DIR}"
)
add_dependencies(pigpio::pigpio pigpio_external)

# ---------------------------------------------------------------------------
# Main executable
# ---------------------------------------------------------------------------
add_executable(webrelais
    src/main.cpp
    src/gpio_controller.cpp
)

add_dependencies(webrelais pigpio_external)

target_include_directories(webrelais PRIVATE
    src/
    "${PIGPIO_INCLUDE_DIR}"
)

find_library(RT_LIB rt REQUIRED)
find_library(PTHREAD_LIB pthread REQUIRED)

target_link_libraries(webrelais PRIVATE
    pigpio::pigpio
    httplib::httplib
    ${RT_LIB}
    ${PTHREAD_LIB}
)

# Make sure the shared library can be found at runtime (rpath)
set_target_properties(webrelais PROPERTIES
    BUILD_RPATH "${PIGPIO_LIB_DIR}"
    INSTALL_RPATH "${PIGPIO_LIB_DIR}"
)

# Install target
install(TARGETS webrelais DESTINATION bin)

message(STATUS "Build type:     ${CMAKE_BUILD_TYPE}")
message(STATUS "pigpio install: ${PIGPIO_INSTALL_DIR}")
