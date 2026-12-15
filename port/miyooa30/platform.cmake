# ============================================================================
# platform.cmake
#
# Miyoo A30 dependency setup for the DoomRPG PC port.
#
# Included from the top-level CMakeLists when -DMIYOO_A30=ON.  The toolchain
# file lives in port/miyooa30/toolchain-a30.cmake; this file only points CMake
# at the A30 root filesystem and headers that the a30-toolchain image already
# carries.
# ============================================================================

if(NOT MIYOO_A30)
    return()
endif()

set(A30_SYSROOT "/workspace/miyooa30" CACHE PATH "Miyoo A30 target root filesystem")
set(A30_LIBDIR "${A30_SYSROOT}/usr/miyoo/lib" CACHE PATH "A30 runtime libraries")

set(A30_SDL2_INCLUDE_DIR "/workspace/SDL2-2.26.1/include" CACHE PATH "SDL2 headers")
set(A30_SDL2_LIBRARY "${A30_LIBDIR}/libSDL2-2.0.so.0" CACHE FILEPATH "SDL2 runtime library")
set(A30_SDL2_MIXER_LIBRARY "${A30_LIBDIR}/libSDL2_mixer-2.0.so.0" CACHE FILEPATH "SDL2_mixer runtime library")

set(A30_ZLIB_INCLUDE_DIR "/opt/a30sysroot/usr/include" CACHE PATH "Cross zlib headers")
set(A30_ZLIB_LIBRARY "/opt/a30sysroot/usr/lib/libz.a" CACHE FILEPATH "Cross zlib static library")

foreach(_a30_path IN ITEMS
        "${A30_SDL2_INCLUDE_DIR}/SDL.h"
        "${A30_SDL2_LIBRARY}"
        "${A30_SDL2_MIXER_LIBRARY}"
        "${A30_ZLIB_INCLUDE_DIR}/zlib.h"
        "${A30_ZLIB_LIBRARY}")
    if(NOT EXISTS "${_a30_path}")
        message(FATAL_ERROR "Miyoo A30 dependency missing: ${_a30_path}")
    endif()
endforeach()

message(STATUS "Miyoo A30: sysroot ${A30_SYSROOT}")
message(STATUS "Miyoo A30: SDL2 ${A30_SDL2_LIBRARY}")
message(STATUS "Miyoo A30: SDL2_mixer ${A30_SDL2_MIXER_LIBRARY}")

# The device SDL2_mixer is 2.0.1; its header is vendored in
# port/miyooa30/include so the ABI matches the library that actually runs on
# the A30.
include_directories(SYSTEM "${A30_SDL2_INCLUDE_DIR}")
include_directories(SYSTEM "${CMAKE_SOURCE_DIR}/port/miyooa30/include")
include_directories(SYSTEM "${A30_ZLIB_INCLUDE_DIR}")
link_directories("${A30_LIBDIR}" "${A30_SYSROOT}/lib")

# SDL2_mixer on the device links libmad for MP3 support.  The final binary does
# not use MP3 directly, but the linker still needs the library to resolve the
# mixer's transitive symbols; the device provides it in /lib.
add_link_options(-Wl,-rpath-link,${A30_SYSROOT}/lib)

add_library(SDL2::SDL2 SHARED IMPORTED)
set_target_properties(SDL2::SDL2 PROPERTIES
    IMPORTED_LOCATION "${A30_SDL2_LIBRARY}"
    INTERFACE_INCLUDE_DIRECTORIES "${A30_SDL2_INCLUDE_DIR}")

add_library(SDL2::mixer SHARED IMPORTED)
set_target_properties(SDL2::mixer PROPERTIES
    IMPORTED_LOCATION "${A30_SDL2_MIXER_LIBRARY}"
    INTERFACE_INCLUDE_DIRECTORIES "${A30_SDL2_INCLUDE_DIR};${CMAKE_SOURCE_DIR}/port/miyooa30/include")

add_library(ZLIB::ZLIB STATIC IMPORTED)
set_target_properties(ZLIB::ZLIB PROPERTIES
    IMPORTED_LOCATION "${A30_ZLIB_LIBRARY}"
    INTERFACE_INCLUDE_DIRECTORIES "${A30_ZLIB_INCLUDE_DIR}")

# Runtime-path placeholders so the device loader finds the mali SDL2 and the
# mixer that the launcher puts on LD_LIBRARY_PATH.
set(CMAKE_INSTALL_RPATH "\$ORIGIN/lib:/usr/miyoo/lib:/usr/miyoo/lib/sdl2:/usr/lib")
set(CMAKE_BUILD_WITH_INSTALL_RPATH ON)

add_compile_definitions(
    MIYOO_A30=1
    PLATFORM_MIYOO=1
    MIYOO=1
    TARGET_A30=1
    TARGET_HANDHELD=1
    HANDHELD=1
    _FILE_OFFSET_BITS=64
    _GNU_SOURCE=1
)

# The code uses fixed-point arithmetic and a few type-punning tricks; keep the
# compiler from applying strict-aliasing assumptions to it.
add_compile_options(-fno-strict-aliasing -fwrapv)

# The A30 device has no libstdc++ requirement (the port is C only), but the
# toolchain's static runtime flags are harmless.
add_link_options(-Wl,--gc-sections)
