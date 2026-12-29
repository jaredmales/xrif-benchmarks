cmake_minimum_required(VERSION 3.15)
project(xrif_benchmarks LANGUAGES C)
include(CTest)

set(XRIF_SOURCE_DIR "" CACHE PATH "XRIF source checkout for development builds")
set(XRIF_REVISION "" CACHE STRING "XRIF Git revision for an installed build")
find_package(Git QUIET)

function(git_revision directory output)
    if(GIT_FOUND AND EXISTS "${directory}/.git")
        execute_process(COMMAND "${GIT_EXECUTABLE}" rev-parse --verify HEAD
            WORKING_DIRECTORY "${directory}" OUTPUT_VARIABLE revision
            OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
        if(revision MATCHES "^[0-9a-f]+$")
            set(${output} "${revision}" PARENT_SCOPE)
        endif()
    endif()
endfunction()

# Limit these settings to the library subdirectory. Older XRIF checkouts also
# contain a benchmark target, which would collide with this project.
function(add_xrif)
    set(CMAKE_POLICY_DEFAULT_CMP0077 NEW)
    set(BUILD_TESTING OFF)
    set(XRIF_BUILD_BENCHMARKS OFF)
    add_subdirectory("${XRIF_SOURCE_DIR}" xrif EXCLUDE_FROM_ALL)
endfunction()

git_revision("${PROJECT_SOURCE_DIR}" benchmark_revision)
set(development 0)
if(XRIF_SOURCE_DIR)
    set(development 1)
    add_xrif()
    set(XRIF_REVISION "")
    git_revision("${XRIF_SOURCE_DIR}" XRIF_REVISION)
else()
    find_package(xrif CONFIG REQUIRED)
    if(XRIF_REVISION AND NOT XRIF_REVISION MATCHES "^[0-9a-fA-F]+$")
        message(FATAL_ERROR "XRIF_REVISION must be a hexadecimal Git revision")
    endif()
endif()

# Both exported and in-tree targets declare their enabled codec dependencies.
get_target_property(xrif_dependencies xrif::xrif-shared INTERFACE_LINK_LIBRARIES)
foreach(feature ZLIB ZSTD XZ OPENMP)
    set(XRIF_HAVE_${feature} 0)
endforeach()
if("ZLIB::ZLIB" IN_LIST xrif_dependencies)
    set(XRIF_HAVE_ZLIB 1)
endif()
if("ZSTD::ZSTD" IN_LIST xrif_dependencies)
    set(XRIF_HAVE_ZSTD 1)
endif()
if("LibLZMA::LibLZMA" IN_LIST xrif_dependencies)
    set(XRIF_HAVE_XZ 1)
endif()
if("xrif::OpenMP" IN_LIST xrif_dependencies)
    set(XRIF_HAVE_OPENMP 1)
endif()

set(xrif_runner_sources src/runner.c src/synthetic.c src/xrif_backend.c src/mean.c src/spatial.c)
if(development)
    list(APPEND xrif_runner_sources experiments/mean/predictors.c)
endif()

function(configure_runner target)
    target_compile_features(${target} PRIVATE c_std_11)
    target_include_directories(${target} PUBLIC src external)
    target_compile_definitions(${target} PUBLIC BENCH_DEVELOPMENT=${development}
        BENCH_SUITE_REVISION="${benchmark_revision}"
        PRIVATE BENCH_REVISION="${XRIF_REVISION}" BENCH_BUILD_TYPE="$<CONFIG>")
endfunction()

add_library(xrif_benchmark_common STATIC ${xrif_runner_sources})
configure_runner(xrif_benchmark_common)
target_link_libraries(xrif_benchmark_common PUBLIC xrif::xrif-shared)

# Keep optional dependencies private to the benchmark executables.
function(benchmark_dependency feature library header)
    set(package "${library}")
    if(feature STREQUAL "JXL")
        set(package libjxl)
    endif()
    set(option_name XRIF_BENCHMARK_${feature})
    set(${option_name} AUTO CACHE STRING "${feature} support for benchmarks (AUTO, ON, OFF)")
    set_property(CACHE ${option_name} PROPERTY STRINGS AUTO ON OFF)
    string(TOUPPER "${${option_name}}" mode)
    if(NOT mode MATCHES "^(AUTO|ON|OFF)$")
        message(FATAL_ERROR "${option_name} must be AUTO, ON or OFF")
    endif()

    set(dependency "")
    if(NOT mode STREQUAL "OFF")
        find_package(PkgConfig QUIET)
        if(PkgConfig_FOUND)
            pkg_check_modules(BENCH_${feature} QUIET IMPORTED_TARGET ${package})
        endif()
        if(TARGET PkgConfig::BENCH_${feature})
            set(dependency PkgConfig::BENCH_${feature})
        else()
            find_path(BENCH_${feature}_INCLUDE_DIR ${header})
            find_library(BENCH_${feature}_LIBRARY NAMES ${library})
            if(BENCH_${feature}_INCLUDE_DIR AND BENCH_${feature}_LIBRARY)
                set(dependency xrif_benchmark_${library})
                add_library(${dependency} UNKNOWN IMPORTED)
                set_target_properties(${dependency} PROPERTIES
                    IMPORTED_LOCATION "${BENCH_${feature}_LIBRARY}"
                    INTERFACE_INCLUDE_DIRECTORIES "${BENCH_${feature}_INCLUDE_DIR}")
            endif()
        endif()
        # Older Blosc2 installations may lack the context accessors used to verify settings.
        if(dependency AND feature STREQUAL "BLOSC2")
            include(CheckCSourceCompiles)
            set(CMAKE_REQUIRED_LIBRARIES "${dependency}")
            unset(BENCH_BLOSC2_CONTEXT_API CACHE)
            check_c_source_compiles([=[
                #include <blosc2.h>
                int main(void) {
                    blosc2_cparams c = BLOSC2_CPARAMS_DEFAULTS;
                    blosc2_dparams d = BLOSC2_DPARAMS_DEFAULTS;
                    blosc2_context *enc = blosc2_create_cctx(c);
                    blosc2_context *dec = blosc2_create_dctx(d);
                    int rc = blosc2_ctx_get_cparams(enc, &c) || blosc2_ctx_get_dparams(dec, &d);
                    blosc2_free_ctx(enc);
                    blosc2_free_ctx(dec);
                    return rc || blosc2_compname_to_compcode("zstd") != BLOSC_ZSTD;
                }
            ]=] BENCH_BLOSC2_CONTEXT_API)
            if(NOT BENCH_BLOSC2_CONTEXT_API)
                set(dependency "")
            endif()
        endif()
        if(dependency AND feature STREQUAL "JXL")
            include(CheckCSourceCompiles)
            set(CMAKE_REQUIRED_LIBRARIES "${dependency}")
            unset(BENCH_JXL_FRAME_API CACHE)
            check_c_source_compiles([=[
                #include <jxl/encode.h>
                #include <jxl/decode.h>
                int main(void) {
                    JxlEncoder *enc = JxlEncoderCreate(NULL);
                    JxlEncoderFrameSettings *frame = JxlEncoderFrameSettingsCreate(enc, NULL);
                    int rc = JxlEncoderSetFrameLossless(frame, JXL_TRUE) ||
                        JxlEncoderFrameSettingsSetOption(frame, JXL_ENC_FRAME_SETTING_EFFORT, 1);
                    JxlEncoderDestroy(enc);
                    return rc || JxlEncoderVersion() != JxlDecoderVersion();
                }
            ]=] BENCH_JXL_FRAME_API)
            if(NOT BENCH_JXL_FRAME_API)
                set(dependency "")
            endif()
        endif()
        if(NOT dependency AND mode STREQUAL "ON")
            message(FATAL_ERROR "${option_name}=ON requires compatible ${feature} headers and library")
        endif()
    endif()
    set(${library}_target "${dependency}" PARENT_SCOPE)
endfunction()

benchmark_dependency(CFITSIO cfitsio fitsio.h)
benchmark_dependency(BLOSC2 blosc2 blosc2.h)
benchmark_dependency(JXL jxl jxl/encode.h)
option(XRIF_BENCHMARK_RICE "Build the vendored Rice comparison" ON)

if(cfitsio_target)
    target_sources(xrif_benchmark_common PRIVATE src/fits_input.c)
    target_link_libraries(xrif_benchmark_common PRIVATE ${cfitsio_target})
endif()
if(XRIF_BENCHMARK_RICE)
    target_sources(xrif_benchmark_common PRIVATE external/cfitsio/ricecomp.c)
endif()
if(blosc2_target)
    target_link_libraries(xrif_benchmark_common PRIVATE ${blosc2_target})
endif()
if(XRIF_BENCHMARK_RICE OR blosc2_target)
    target_sources(xrif_benchmark_common PRIVATE src/comparisons.c)
endif()
if(jxl_target)
    target_sources(xrif_benchmark_common PRIVATE src/jxl_backend.c)
    target_link_libraries(xrif_benchmark_common PRIVATE ${jxl_target})
endif()
foreach(feature cfitsio blosc2 jxl)
    set(benchmark_${feature} 0)
    if(${feature}_target)
        set(benchmark_${feature} 1)
    endif()
endforeach()
target_compile_definitions(xrif_benchmark_common PUBLIC
    BENCH_HAVE_CFITSIO=${benchmark_cfitsio}
    BENCH_HAVE_RICE=$<BOOL:${XRIF_BENCHMARK_RICE}>
    BENCH_HAVE_JXL=${benchmark_jxl}
    BENCH_HAVE_BLOSC2=${benchmark_blosc2})

add_executable(xrif_benchmark src/main.c)
target_compile_features(xrif_benchmark PRIVATE c_std_11)
target_link_libraries(xrif_benchmark PRIVATE xrif_benchmark_common)

option(XRIF_BENCHMARK_HYBRID_PROFILE "Build single-worker Hybrid CPU diagnostics on Linux" OFF)
if(XRIF_BENCHMARK_HYBRID_PROFILE)
    if(NOT development)
        message(FATAL_ERROR "Hybrid profiling requires -DXRIF_SOURCE_DIR=<XRIF checkout>")
    endif()
    if(NOT CMAKE_SYSTEM_NAME STREQUAL "Linux" OR NOT XRIF_HAVE_ZLIB OR NOT XRIF_HAVE_ZSTD)
        message(FATAL_ERROR "Hybrid profiling requires Linux, zlib and Zstd")
    endif()
    # Compile just the instrumented codec into the executable. The static archive
    # supplies the other XRIF objects, leaving both installed libraries untouched.
    add_executable(xrif_hybrid_profile src/main.c ${xrif_runner_sources}
        profiling/hybrid_profile.c "${XRIF_SOURCE_DIR}/src/xrif_compress_hybrid.c")
    configure_runner(xrif_hybrid_profile)
    target_include_directories(xrif_hybrid_profile PRIVATE profiling)
    target_compile_definitions(xrif_hybrid_profile PRIVATE XRIF_PROFILE_HYBRID=1
        BENCH_HAVE_CFITSIO=${benchmark_cfitsio} BENCH_HAVE_RICE=0 BENCH_HAVE_JXL=0 BENCH_HAVE_BLOSC2=0)
    target_link_libraries(xrif_hybrid_profile PRIVATE xrif::xrif-static)
    set(XRIF_PROFILE_ZLIB_ARCHIVE "" CACHE FILEPATH "Optional static zlib for GNU gprof on glibc")
    if(XRIF_PROFILE_ZLIB_ARCHIVE)
        target_compile_definitions(xrif_hybrid_profile PRIVATE XRIF_PROFILE_GPROF=1)
        set_property(TARGET xrif_hybrid_profile APPEND_STRING PROPERTY LINK_FLAGS " -pg")
        target_link_libraries(xrif_hybrid_profile PRIVATE "${XRIF_PROFILE_ZLIB_ARCHIVE}")
    endif()
    if(cfitsio_target)
        target_sources(xrif_hybrid_profile PRIVATE src/fits_input.c)
        target_link_libraries(xrif_hybrid_profile PRIVATE ${cfitsio_target})
    endif()
endif()
message(STATUS "XRIF benchmark: synthetic INT16, FITS=${benchmark_cfitsio}, LZ4, LZ4HC, FastLZ, XRIF Rice, zlib=${XRIF_HAVE_ZLIB}, Zstd=${XRIF_HAVE_ZSTD}, XZ=${XRIF_HAVE_XZ}, OpenMP=${XRIF_HAVE_OPENMP}")

message(STATUS "XRIF benchmark comparisons: Rice=${XRIF_BENCHMARK_RICE}, Blosc2=${benchmark_blosc2}, JPEG XL=${benchmark_jxl}")

if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
