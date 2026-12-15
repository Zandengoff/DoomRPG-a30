# ============================================================================
# Miyoo A30 dependency wrapper (guarded by MIYOO_A30; a no-op otherwise)
#
# The platform file and its vendored SDL_mixer header live in
# port/miyooa30/.  A30_PLATFORM_FILE (or the A30_PLATFORM_FILE / A30DEPS
# environment variables) can point at an out-of-tree copy while iterating on
# the build infrastructure.
# ============================================================================
if(NOT MIYOO_A30)
    return()
endif()

set(_a30_default_platform_file
    "${CMAKE_CURRENT_LIST_DIR}/../port/miyooa30/platform.cmake")

set(_a30_platform_file "${_a30_default_platform_file}")
if(DEFINED A30_PLATFORM_FILE AND A30_PLATFORM_FILE)
    set(_a30_platform_file "${A30_PLATFORM_FILE}")
elseif(DEFINED ENV{A30_PLATFORM_FILE} AND EXISTS "$ENV{A30_PLATFORM_FILE}")
    set(_a30_platform_file "$ENV{A30_PLATFORM_FILE}")
elseif(DEFINED ENV{A30DEPS} AND EXISTS "$ENV{A30DEPS}")
    set(_a30_platform_file "$ENV{A30DEPS}")
endif()

if(NOT EXISTS "${_a30_platform_file}")
    message(FATAL_ERROR
        "MIYOO_A30 is ON but the A30 platform file was not found at "
        "'${_a30_platform_file}'. Pass -DA30_PLATFORM_FILE=<path> or set "
        "A30_PLATFORM_FILE / A30DEPS in the environment.")
endif()

include("${_a30_platform_file}")
