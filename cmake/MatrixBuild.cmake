# Configures and builds the four Release variants:
#   MSVC  x86, MSVC  x64, ClangCL x86, ClangCL x64
# The inner project is this same source tree with ASIOUTIL_BUILD_ALL left OFF.

find_program(ASIOUTIL_VSWHERE vswhere
    PATHS
        "$ENV{ProgramFiles\(x86\)}/Microsoft Visual Studio/Installer"
        "$ENV{ProgramFiles}/Microsoft Visual Studio/Installer")
if(NOT ASIOUTIL_VSWHERE)
    message(FATAL_ERROR "vswhere.exe was not found. Install Visual Studio with the MSVC x86/x64 toolset.")
endif()

execute_process(
    COMMAND "${ASIOUTIL_VSWHERE}" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64
            -property installationVersion
    OUTPUT_VARIABLE ASIOUTIL_VS_VERSION
    OUTPUT_STRIP_TRAILING_WHITESPACE
    RESULT_VARIABLE ASIOUTIL_VS_RESULT)
if(NOT ASIOUTIL_VS_RESULT EQUAL 0 OR ASIOUTIL_VS_VERSION STREQUAL "")
    message(FATAL_ERROR "Visual Studio with the MSVC x86 and x64 toolsets was not found.")
endif()
string(REGEX MATCH "^[0-9]+" ASIOUTIL_VS_MAJOR "${ASIOUTIL_VS_VERSION}")

execute_process(COMMAND "${CMAKE_COMMAND}" --help OUTPUT_VARIABLE ASIOUTIL_CMAKE_HELP)
string(REGEX MATCH "Visual Studio ${ASIOUTIL_VS_MAJOR} [0-9]+" ASIOUTIL_VS_GENERATOR "${ASIOUTIL_CMAKE_HELP}")
if(NOT ASIOUTIL_VS_GENERATOR)
    message(FATAL_ERROR
        "CMake has no Visual Studio ${ASIOUTIL_VS_MAJOR} generator. "
        "Install a CMake build that knows this Visual Studio version.")
endif()

execute_process(
    COMMAND "${ASIOUTIL_VSWHERE}" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Llvm.Clang
            -property installationPath
    OUTPUT_VARIABLE ASIOUTIL_CLANG_VS
    OUTPUT_STRIP_TRAILING_WHITESPACE)
if(ASIOUTIL_CLANG_VS STREQUAL "")
    message(FATAL_ERROR
        "The Visual Studio C++ Clang tools are not installed. "
        "Install the \"C++ Clang tools for Windows\" component (toolset ClangCL).")
endif()

message(STATUS "ASIOUtil matrix generator: ${ASIOUTIL_VS_GENERATOR}")

include(FetchContent)
set(FETCHCONTENT_QUIET FALSE)
set(FETCHCONTENT_BASE_DIR "${CMAKE_BINARY_DIR}/_deps")

# Source-only population: the outer project has no languages, so the
# dependency trees must not be added with FetchContent_MakeAvailable().
if(POLICY CMP0169)
    cmake_policy(SET CMP0169 OLD)
endif()

FetchContent_Declare(asiosdk
    URL "https://download.steinberg.net/sdk_downloads/ASIO-SDK_2.3.5_2026-12-10.zip"
    URL_HASH SHA1=9f20df02a08ead3eb65dafc8473aefddc8780956
    USES_TERMINAL_DOWNLOAD TRUE)
FetchContent_GetProperties(asiosdk)
if(NOT asiosdk_POPULATED)
    FetchContent_Populate(asiosdk)
endif()

FetchContent_Declare(dechamps_cpputil
    GIT_REPOSITORY "${ASIOUTIL_CPPUTIL_GIT_REPOSITORY}"
    GIT_TAG "${ASIOUTIL_CPPUTIL_GIT_TAG}"
    GIT_SHALLOW FALSE)
FetchContent_GetProperties(dechamps_cpputil)
if(NOT dechamps_cpputil_POPULATED)
    FetchContent_Populate(dechamps_cpputil)
endif()

if(POLICY CMP0225)
    cmake_policy(SET CMP0225 NEW)
endif()
include(ExternalProject)

function(asioutil_add_variant target_name compiler_tag platform toolset)
    set(generator_args
        SOURCE_DIR "${CMAKE_SOURCE_DIR}"
        BINARY_DIR "${CMAKE_BINARY_DIR}/${target_name}"
        CMAKE_GENERATOR "${ASIOUTIL_VS_GENERATOR}"
        CMAKE_GENERATOR_PLATFORM "${platform}")
    if(NOT toolset STREQUAL "")
        list(APPEND generator_args CMAKE_GENERATOR_TOOLSET "${toolset}")
    endif()

    if(platform STREQUAL "Win32")
        set(arch_name "x86")
    else()
        set(arch_name "x64")
    endif()
    set(install_prefix "${CMAKE_BINARY_DIR}/install/${compiler_tag}/${arch_name}")
    file(TO_CMAKE_PATH "${install_prefix}" install_prefix)
    file(TO_CMAKE_PATH "${asiosdk_SOURCE_DIR}" asiosdk_source)
    file(TO_CMAKE_PATH "${dechamps_cpputil_SOURCE_DIR}" cpputil_source)

    ExternalProject_Add(${target_name}
        ${generator_args}
        CMAKE_ARGS
            -DASIOUTIL_BUILD_ALL=OFF
            -DCMAKE_INSTALL_PREFIX=${install_prefix}
            -DFETCHCONTENT_SOURCE_DIR_ASIOSDK=${asiosdk_source}
            -DFETCHCONTENT_SOURCE_DIR_DECHAMPS_CPPUTIL=${cpputil_source}
            -DASIOUTIL_CPPUTIL_GIT_REPOSITORY=${ASIOUTIL_CPPUTIL_GIT_REPOSITORY}
            -DASIOUTIL_CPPUTIL_GIT_TAG=${ASIOUTIL_CPPUTIL_GIT_TAG}
        BUILD_COMMAND "${CMAKE_COMMAND}" --build <BINARY_DIR> --config Release
        INSTALL_COMMAND "${CMAKE_COMMAND}" --install <BINARY_DIR> --config Release
        BUILD_ALWAYS TRUE
        USES_TERMINAL_CONFIGURE TRUE
        USES_TERMINAL_BUILD TRUE)
endfunction()

asioutil_add_variant(asioutil-msvc-x86  msvc  Win32 "")
asioutil_add_variant(asioutil-msvc-x64  msvc  x64   "")
asioutil_add_variant(asioutil-clang-x86 clang Win32 ClangCL)
asioutil_add_variant(asioutil-clang-x64 clang x64   ClangCL)

add_custom_target(asioutil-all
    DEPENDS asioutil-msvc-x86 asioutil-msvc-x64 asioutil-clang-x86 asioutil-clang-x64)
