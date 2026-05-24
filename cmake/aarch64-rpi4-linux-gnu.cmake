# https://cmake.org/cmake/help/book/mastering-cmake/chapter/Cross%20Compiling%20With%20CMake.html

# Cross-compilation system information
set(CMAKE_SYSTEM_NAME Linux)
set(CMAKE_SYSTEM_PROCESSOR aarch64)

# The sysroot contains all the libraries we might need to link against and 
# possibly headers we need for compilation
set(CMAKE_SYSROOT /home/user/toolchain/rpi/x-tools/aarch64-rpi3-linux-gnu/aarch64-rpi3-linux-gnu/sysroot)
set(CMAKE_FIND_ROOT_PATH ${CMAKE_SYSROOT}) 
set(CMAKE_LIBRARY_ARCHITECTURE aarch64-linux-gnu)


# Set the compilers for C, C++ and Fortran
set(RPI_TOOLCHAIN_BIN_DIR "/home/user/toolchain/rpi/x-tools/aarch64-rpi3-linux-gnu/bin")
set(CMAKE_C_COMPILER ${RPI_TOOLCHAIN_BIN_DIR}/aarch64-rpi3-linux-gnu-gcc CACHE FILEPATH "C compiler")
set(CMAKE_CXX_COMPILER ${RPI_TOOLCHAIN_BIN_DIR}/aarch64-rpi3-linux-gnu-g++ CACHE FILEPATH "C++ compiler")

# Set the architecture-specific compiler flags
# RPi4 uses Cortex-A72 processor
set(ARCH_FLAGS "-mcpu=cortex-a72")
set(CMAKE_C_FLAGS_INIT ${ARCH_FLAGS})
set(CMAKE_CXX_FLAGS_INIT ${ARCH_FLAGS})
set(CMAKE_Fortran_FLAGS_INIT ${ARCH_FLAGS})

# Don't look for programs in the sysroot (these are ARM programs, they won't run
# on the build machine)
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
# Only look for libraries, headers and packages in the sysroot, don't look on 
# the build machine
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)

set(CPACK_DEBIAN_PACKAGE_ARCHITECTURE arm64)
