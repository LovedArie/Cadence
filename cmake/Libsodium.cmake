# libsodium, built from its released source as a static library (ADR-005).
#
# libsodium's own build is autotools, which is not available on every
# machine Cadence builds on (Windows with MinGW, the Android NDK). Its
# portable C code needs no configure step, so this file compiles it
# directly: no assembly and no SIMD paths, only the reference
# implementations. Speed is not a concern for a few kilobytes a day.
#
# The archive is pinned by its SHA-256. To move to a new release, change
# the version and the hash together, and re-run the crypto tests (they
# include published test vectors).

include(FetchContent)
enable_language(C)

set(CADENCE_SODIUM_VERSION 1.0.20)
FetchContent_Declare(cadence_libsodium
    URL https://github.com/jedisct1/libsodium/releases/download/${CADENCE_SODIUM_VERSION}-RELEASE/libsodium-${CADENCE_SODIUM_VERSION}.tar.gz
    URL_HASH SHA256=ebb65ef6ca439333c2bb41a0c1990587288da07f6c7fd07cb3a18cc18d30ce19
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
    # The archive has no CMakeLists.txt; this stops CMake looking for one.
    SOURCE_SUBDIR cadence-no-cmake
)
FetchContent_MakeAvailable(cadence_libsodium)

set(_sodium_root ${cadence_libsodium_SOURCE_DIR}/src/libsodium)
file(GLOB_RECURSE _sodium_sources CONFIGURE_DEPENDS ${_sodium_root}/*.c)

# version.h is normally written by configure; the archive ships a ready
# copy for its Visual Studio projects. It sits beside the other headers,
# which it includes by bare name.
configure_file(${cadence_libsodium_SOURCE_DIR}/builds/msvc/version.h
               ${_sodium_root}/include/sodium/version.h COPYONLY)

add_library(cadence_sodium STATIC ${_sodium_sources})
set_target_properties(cadence_sodium PROPERTIES C_STANDARD 99 C_EXTENSIONS ON)
target_include_directories(cadence_sodium
    SYSTEM PUBLIC ${_sodium_root}/include
    PRIVATE ${_sodium_root}/include/sodium
)
target_compile_definitions(cadence_sodium
    PUBLIC SODIUM_STATIC
    PRIVATE CONFIGURED=1 NATIVE_LITTLE_ENDIAN=1
)
if(CMAKE_SIZEOF_VOID_P EQUAL 8 AND NOT MSVC)
    # 128-bit integers: the faster 64-bit field arithmetic.
    target_compile_definitions(cadence_sodium PRIVATE HAVE_TI_MODE=1)
endif()
if(WIN32)
    target_link_libraries(cadence_sodium PRIVATE advapi32) # RtlGenRandom
else()
    target_compile_definitions(cadence_sodium PRIVATE
        HAVE_PTHREAD=1 HAVE_GETPID=1 HAVE_NANOSLEEP=1 HAVE_RAISE=1 HAVE_SYSCONF=1
        HAVE_SYS_MMAN_H=1 HAVE_MMAP=1 HAVE_MPROTECT=1 HAVE_MLOCK=1 HAVE_MADVISE=1
        HAVE_POSIX_MEMALIGN=1 HAVE_WEAK_SYMBOLS=1 HAVE_ATOMIC_OPS=1 _GNU_SOURCE=1
    )
    if(NOT ANDROID)
        find_package(Threads REQUIRED)
        target_link_libraries(cadence_sodium PRIVATE Threads::Threads)
    endif()
endif()
# Third-party code: its warnings are not ours to fix.
if(MSVC)
    target_compile_options(cadence_sodium PRIVATE /w)
else()
    target_compile_options(cadence_sodium PRIVATE -w)
endif()
