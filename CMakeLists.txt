cmake_minimum_required(VERSION 3.10)

# Enable cross-compilation against the IEDOS Buildroot SDK (Orange Pi PC 2
# or Orange Pi One). Pass -DCROSS_COMPILE=ON at configure time to build for
# the target; leave OFF (default) to build natively on the host.
# Board selection: -DIEDOS_BOARD=orangepi-pc2 (aarch64, default)
#                  -DIEDOS_BOARD=orangepi-one  (arm 32-bit).
option(CROSS_COMPILE "Enable cross-compilation with the IEDOS Buildroot SDK toolchain" OFF)

if(CROSS_COMPILE)
    include("${CMAKE_CURRENT_LIST_DIR}/cmake/toolchain.cmake")
endif()

project(IED C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

include(third_party/CMakeLists.txt)

find_package(PkgConfig QUIET)
if(PkgConfig_FOUND)
    # При CROSS_COMPILE=ON toolchain.cmake настроит pkg-config на sysroot SDK.
    pkg_check_modules(LIBGPIOD QUIET libgpiod)
endif()

if(NOT LIBGPIOD_FOUND)
    # Запасной путь: найти заголовок и библиотеку напрямую (в sysroot при кросс-сборке).
    find_path(LIBGPIOD_INCLUDE_DIR gpiod.h)
    find_library(LIBGPIOD_LIBRARY gpiod)
    if(LIBGPIOD_INCLUDE_DIR AND LIBGPIOD_LIBRARY)
        set(LIBGPIOD_FOUND TRUE)
    endif()
endif()

if(NOT LIBGPIOD_FOUND)
    message(WARNING
        "libgpiod не найдена — пример blink_led не будет собран.\n"
        "Для кросс-сборки укажите SDK: export IEDOS_SDK=<..._sdk-buildroot>.\n"
        "Для сборки на хосте установите libgpiod-dev или собирайте с CROSS_COMPILE=ON.")
    return()
endif()



# Add executable
add_executable(ied_exe src/main.c src/goose.c src/gpio.c)

# Add include directories
target_include_directories(ied_exe PRIVATE include ${LIBIEC_INCLUDES} ${LIBGPIOD_INCLUDE_DIRS})

# Set compiler options
target_compile_options(ied_exe PRIVATE -Wall -Wextra -pedantic)
target_link_libraries(ied_exe PRIVATE iec61850 ${LIBGPIOD_LIBRARIES})

# Examples (GPIO и т.п.), только пакеты из SDK; BUILD_EXAMPLES=OFF их отключает.
option(BUILD_EXAMPLES "Build examples/ (requires libgpiod from the SDK sysroot)" ON)
if(BUILD_EXAMPLES)
    add_subdirectory(examples)
endif()


