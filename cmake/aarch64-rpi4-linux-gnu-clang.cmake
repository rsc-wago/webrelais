# https://cmake.org/cmake/help/book/mastering-cmake/chapter/Cross%20Compiling%20With%20CMake.html

# Cross-compilation system information
set(CMAKE_SYSTEM_NAME Linux)
set(CMAKE_SYSTEM_PROCESSOR aarch64)

# The sysroot contains all the libraries we might need to link against and 
# possibly headers we need for compilation
set(CMAKE_SYSROOT /home/user/toolchain/rpi/x-tools/aarch64-rpi3-linux-gnu/aarch64-rpi3-linux-gnu/sysroot)
set(CMAKE_FIND_ROOT_PATH ${CMAKE_SYSROOT}) 
set(CMAKE_LIBRARY_ARCHITECTURE aarch64-linux-gnu)

# Select the GCC toolchain to use
set(RPI_GCC_TOOLCHAIN_BIN_DIR "/home/user/toolchain/rpi/x-tools/aarch64-rpi3-linux-gnu/bin")
set(RPI_C_COMPILER ${RPI_GCC_TOOLCHAIN_BIN_DIR}/aarch64-rpi3-linux-gnu-gcc)

# Find Clang
set(RPI_CLANG_PREFIX "" CACHE STRING "Prefix to the Clang command")
set(RPI_CLANG_SUFFIX "" CACHE STRING "Suffix to the Clang command")
set(RPI_C_COMPILER_CLANG ${RPI_CLANG_PREFIX}clang${RPI_CLANG_SUFFIX}
    CACHE FILEPATH "Full name or path of the clang command")
set(RPI_CXX_COMPILER_CLANG ${RPI_CLANG_PREFIX}clang++${RPI_CLANG_SUFFIX}
    CACHE FILEPATH "Full name or path of the clang++ command")
# Use Clang as the cross-compiler
set(CMAKE_C_COMPILER ${RPI_C_COMPILER_CLANG} CACHE FILEPATH "C compiler")
set(CMAKE_CXX_COMPILER ${RPI_CXX_COMPILER_CLANG} CACHE FILEPATH "C++ compiler")

# Get the machine triple from GCC
execute_process(COMMAND ${RPI_C_COMPILER} -dumpmachine
                OUTPUT_VARIABLE RPI_GCC_TRIPLE_EFFECTIVE
                OUTPUT_STRIP_TRAILING_WHITESPACE)
set(RPI_GCC_TRIPLE_EFFECTIVE ${RPI_GCC_TRIPLE_EFFECTIVE}
    CACHE STRING "The GNU triple of the toolchain actually in use")
if (NOT RPI_GCC_TRIPLE_EFFECTIVE)
    message(FATAL_ERROR "Unable to determine GCC triple")
endif()

# Get the installation folder from GCC
execute_process(COMMAND ${RPI_C_COMPILER} -print-search-dirs
                OUTPUT_VARIABLE RPI_GCC_INSTALL)
string(REGEX MATCH "(^|\r|\n)install: +([^\r\n]*)" 
       RPI_GCC_INSTALL_LINE ${RPI_GCC_INSTALL})
if (NOT RPI_GCC_INSTALL_LINE)
    message(FATAL_ERROR "Unable to determine GCC installation")
endif()
cmake_path(SET RPI_GCC_INSTALL NORMALIZE ${CMAKE_MATCH_2})
cmake_path(APPEND RPI_GCC_INSTALL "../../../..")
cmake_path(ABSOLUTE_PATH RPI_GCC_INSTALL)
set(RPI_GCC_INSTALL ${RPI_GCC_INSTALL} CACHE PATH "Path to GCC installation")

# Set the architecture-specific compiler flags
# RPi4 uses Cortex-A72 processor
set(ARCH_FLAGS "-mcpu=cortex-a72")
set(CMAKE_C_FLAGS ${ARCH_FLAGS})
set(CMAKE_CXX_FLAGS ${ARCH_FLAGS})
set(CMAKE_Fortran_FLAGS ${ARCH_FLAGS})

# Specify the target triple for clang
set(TARGET_TRIPLE "${RPI_GCC_TRIPLE_EFFECTIVE}")
set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -target ${TARGET_TRIPLE} -isysroot ${CMAKE_SYSROOT}")
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -target ${TARGET_TRIPLE} -isysroot ${CMAKE_SYSROOT}")
set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -target ${TARGET_TRIPLE} --sysroot=${CMAKE_SYSROOT} -L${RPI_GCC_INSTALL}/lib/gcc/${RPI_GCC_TRIPLE_EFFECTIVE}/${CMAKE_CXX_COMPILER_VERSION}")
set(CMAKE_SHARED_LINKER_FLAGS "${CMAKE_SHARED_LINKER_FLAGS} -target ${TARGET_TRIPLE} --sysroot=${CMAKE_SYSROOT} -L${RPI_GCC_INSTALL}/lib/gcc/${RPI_GCC_TRIPLE_EFFECTIVE}/${CMAKE_CXX_COMPILER_VERSION}")
set(CMAKE_MODULE_LINKER_FLAGS "${CMAKE_MODULE_LINKER_FLAGS} -target ${TARGET_TRIPLE} --sysroot=${CMAKE_SYSROOT} -L${RPI_GCC_INSTALL}/lib/gcc/${RPI_GCC_TRIPLE_EFFECTIVE}/${CMAKE_CXX_COMPILER_VERSION}")

# Don't look for programs in the sysroot (these are ARM programs, they won't run
# on the build machine)
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
# Only look for libraries, headers and packages in the sysroot, don't look on 
# the build machine
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)

set(CPACK_DEBIAN_PACKAGE_ARCHITECTURE arm64)
