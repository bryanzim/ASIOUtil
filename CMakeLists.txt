cmake_minimum_required(VERSION 3.24)

# ASIOUTIL_BUILD_ALL configures four inner builds (MSVC and Clang, x86 and x64).
# Each inner build includes this file again with ASIOUTIL_BUILD_ALL left OFF.
option(ASIOUTIL_BUILD_ALL "Build x86 and x64 ASIOUtil with both MSVC and Clang" OFF)
set(ASIOUTIL_CPPUTIL_GIT_REPOSITORY "https://github.com/bryanzim/cpputil.git" CACHE STRING
	"Git repository used when dechamps_cpputil is not already installed")
set(ASIOUTIL_CPPUTIL_GIT_TAG "f953ba815657b0304601aaa18397b62eb9afcfa8" CACHE STRING
	"Git tag or commit used when fetching dechamps_cpputil")

if(ASIOUTIL_BUILD_ALL)
	project(dechamps_ASIOUtil LANGUAGES NONE)
	include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/MatrixBuild.cmake")
	return()
endif()

project(dechamps_ASIOUtil LANGUAGES CXX)

if(NOT WIN32)
	message(FATAL_ERROR "dechamps_ASIOUtil builds on Windows.")
endif()

if(NOT MSVC)
	message(FATAL_ERROR
		"dechamps_ASIOUtil builds with MSVC or clang-cl (the Visual Studio ClangCL toolset). "
		"Configure with the Visual Studio generator, or pass -T ClangCL for Clang.")
endif()

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(dechamps_cpputil CONFIG QUIET)
if(NOT TARGET dechamps_cpputil::endian)
	include(FetchContent)
	FetchContent_Declare(dechamps_cpputil
		GIT_REPOSITORY "${ASIOUTIL_CPPUTIL_GIT_REPOSITORY}"
		GIT_TAG "${ASIOUTIL_CPPUTIL_GIT_TAG}"
		GIT_SHALLOW FALSE
	)
	FetchContent_MakeAvailable(dechamps_cpputil)

	# The installed package exposes headers as dechamps_cpputil/*.h. The in-tree
	# build puts endian.h in the binary dir, so stage the installed layout.
	set(_asioutil_cpputil_include "${CMAKE_CURRENT_BINARY_DIR}/cpputil-include")
	file(MAKE_DIRECTORY "${_asioutil_cpputil_include}/dechamps_cpputil")
	file(COPY
		"${dechamps_cpputil_BINARY_DIR}/endian.h"
		"${dechamps_cpputil_SOURCE_DIR}/exception.h"
		"${dechamps_cpputil_SOURCE_DIR}/find.h"
		"${dechamps_cpputil_SOURCE_DIR}/string.h"
		DESTINATION "${_asioutil_cpputil_include}/dechamps_cpputil")
	if(TARGET endian AND NOT TARGET dechamps_cpputil::endian)
		add_library(dechamps_cpputil::endian ALIAS endian)
	endif()
	if(TARGET string AND NOT TARGET dechamps_cpputil::string)
		add_library(dechamps_cpputil::string ALIAS string)
	endif()
	set(ASIOUTIL_CPPUTIL_INCLUDE_DIR "${_asioutil_cpputil_include}")
endif()
if(NOT TARGET dechamps_cpputil::endian OR NOT TARGET dechamps_cpputil::string)
	message(FATAL_ERROR "dechamps_cpputil was not found and could not be fetched.")
endif()

include(FetchContent)
set(FETCHCONTENT_QUIET FALSE)
if(POLICY CMP0169)
	cmake_policy(SET CMP0169 OLD)
endif()
FetchContent_Declare(asiosdk
	URL "https://download.steinberg.net/sdk_downloads/ASIO-SDK_2.3.5_2026-12-10.zip"
	URL_HASH SHA1=9f20df02a08ead3eb65dafc8473aefddc8780956
	USES_TERMINAL_DOWNLOAD TRUE  # https://gitlab.kitware.com/cmake/cmake/issues/18238#note_440475
)
FetchContent_GetProperties(asiosdk)
if(NOT asiosdk_POPULATED)
  FetchContent_Populate(asiosdk)
endif()

add_definitions(-DDECHAMPS_ASIOUTIL_BUILD)

add_library(asiosdk_ginclude INTERFACE)
target_include_directories(asiosdk_ginclude INTERFACE "$<INSTALL_INTERFACE:include>")

add_library(asiosdk_asioh INTERFACE)
target_include_directories(asiosdk_asioh INTERFACE "$<INSTALL_INTERFACE:include>")

add_library(asiosdk_asiosys INTERFACE)
target_include_directories(asiosdk_asiosys INTERFACE "$<INSTALL_INTERFACE:include>")

add_library(asiosdk_iasiodrv INTERFACE)
target_include_directories(asiosdk_iasiodrv INTERFACE "$<INSTALL_INTERFACE:include>")

add_library(asiosdk_asiolist STATIC "${asiosdk_SOURCE_DIR}/host/pc/asiolist.cpp")
target_include_directories(asiosdk_asiolist
	PUBLIC "$<BUILD_INTERFACE:${asiosdk_SOURCE_DIR}/host/pc>"
	PRIVATE "$<BUILD_INTERFACE:${asiosdk_SOURCE_DIR}>"
	PRIVATE "$<BUILD_INTERFACE:${asiosdk_SOURCE_DIR}/common>"
	INTERFACE "$<INSTALL_INTERFACE:include>"
)

add_library(asiosdk_asiodrivers STATIC "${asiosdk_SOURCE_DIR}/host/asiodrivers.cpp")
target_link_libraries(asiosdk_asiodrivers PRIVATE asiosdk_asiolist)
target_include_directories(asiosdk_asiodrivers
	PRIVATE "$<BUILD_INTERFACE:${asiosdk_SOURCE_DIR}>"
	PRIVATE "$<BUILD_INTERFACE:${asiosdk_SOURCE_DIR}/host>"
	PRIVATE "$<BUILD_INTERFACE:${asiosdk_SOURCE_DIR}/common>"
	INTERFACE "$<INSTALL_INTERFACE:include>"
)

add_library(asiosdk_asio STATIC "${asiosdk_SOURCE_DIR}/common/asio.cpp")
target_link_libraries(asiosdk_asio PRIVATE asiosdk_asiodrivers)
target_include_directories(asiosdk_asio
	PRIVATE "$<BUILD_INTERFACE:${asiosdk_SOURCE_DIR}>"
	PRIVATE "$<BUILD_INTERFACE:${asiosdk_SOURCE_DIR}/common>"
	PRIVATE "$<BUILD_INTERFACE:${asiosdk_SOURCE_DIR}/host>"
	PRIVATE "$<BUILD_INTERFACE:${asiosdk_SOURCE_DIR}/host/pc>"
	INTERFACE "$<INSTALL_INTERFACE:include>"
)

# The Steinberg SDK sources use CRT functions that MSVC and clang-cl flag.
# Keep those third-party translations warning-clean without editing the SDK.
foreach(_asiosdk_target asiosdk_asiolist asiosdk_asiodrivers asiosdk_asio)
	target_compile_definitions(${_asiosdk_target} PRIVATE _CRT_SECURE_NO_WARNINGS)
	if(CMAKE_CXX_COMPILER_ID STREQUAL "Clang" AND CMAKE_CXX_SIMULATE_ID STREQUAL "MSVC")
		target_compile_options(${_asiosdk_target} PRIVATE /clang:-Wno-unused-but-set-variable)
	endif()
endforeach()

add_library(asio STATIC asio.cpp)
target_link_libraries(asio
	PUBLIC asiosdk_asioh
	PUBLIC asiosdk_asiosys
	PRIVATE dechamps_cpputil::endian
	PRIVATE dechamps_cpputil::string
)
target_include_directories(asio
	PUBLIC "$<BUILD_INTERFACE:${asiosdk_SOURCE_DIR}>"
	PUBLIC "$<INSTALL_INTERFACE:include>"
)
if(ASIOUTIL_CPPUTIL_INCLUDE_DIR)
	target_include_directories(asio PRIVATE "${ASIOUTIL_CPPUTIL_INCLUDE_DIR}")
endif()
# clang-cl does not implement MSVC /analyze.
set(_asio_warning_options /WX /W4 /permissive-)
if(NOT (CMAKE_CXX_COMPILER_ID STREQUAL "Clang" AND CMAKE_CXX_SIMULATE_ID STREQUAL "MSVC"))
	list(APPEND _asio_warning_options /analyze)
endif()
target_compile_options(asio PRIVATE ${_asio_warning_options})

install(FILES "${asiosdk_SOURCE_DIR}/host/ginclude.h" "${asiosdk_SOURCE_DIR}/common/asio.h" "${asiosdk_SOURCE_DIR}/common/asiosys.h" "${asiosdk_SOURCE_DIR}/common/iasiodrv.h" DESTINATION include/dechamps_ASIOUtil/asiosdk)
install(TARGETS asiosdk_ginclude asiosdk_asioh asiosdk_asiosys asiosdk_iasiodrv asiosdk_asiolist asiosdk_asiodrivers asiosdk_asio EXPORT dechamps_ASIOUtil-config ARCHIVE DESTINATION lib/dechamps_ASIOUtil)

install(FILES asio.h DESTINATION include/dechamps_ASIOUtil)
install(TARGETS asio EXPORT dechamps_ASIOUtil-config ARCHIVE DESTINATION lib/dechamps_ASIOUtil)

install(EXPORT dechamps_ASIOUtil-config NAMESPACE dechamps_ASIOUtil:: DESTINATION lib/cmake/dechamps_ASIOUtil)
