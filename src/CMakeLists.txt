# CDDL HEADER START
#
# This file and its contents are supplied under the terms of the
# Common Development and Distribution License ("CDDL"), version 1.0.
# You may only use this file in accordance with the terms of version
# 1.0 of the CDDL.
#
# A full copy of the text of the CDDL should have accompanied this
# source.  A copy of the text of the CDDL is also available via the Internet at
# http://www.illumos.org/license/CDDL.
#
# CDDL HEADER END

# Copyright 2016 Saso Kiselkov. All rights reserved.

cmake_minimum_required(VERSION 3.10)
project(xraas2 C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_C_STANDARD 11)

option(XRAAS_EMBED "Build embeddable aircraft-local X-RAAS2 plugin" OFF)
set(ACF_TYPE "0" CACHE STRING "Aircraft-specific build type (0 = generic, 1 = FF_A320)")

if(NOT DEFINED COPYRIGHT_YEAR)
	string(TIMESTAMP COPYRIGHT_YEAR "%Y")
endif()

# Platform-specific variables
if(APPLE)
	set(PLAT_SHORT "mac64")
	set(PLAT_LONG "mac-64")
	set(PLUGIN_BIN_OUTDIR "mac_x64")
elseif(WIN32)
	set(PLAT_SHORT "win64")
	set(PLAT_LONG "win-64")
	set(PLUGIN_BIN_OUTDIR "win_x64")
else()
	set(PLAT_SHORT "lin64")
	set(PLAT_LONG "linux-64")
	set(PLUGIN_BIN_OUTDIR "lin_x64")
endif()

# Build path setup (allow -DLIBACFUTILS=/path/to/libacfutils override)
if(NOT DEFINED LIBACFUTILS OR "${LIBACFUTILS}" STREQUAL "")
	get_filename_component(LIBACFUTILS "${CMAKE_CURRENT_SOURCE_DIR}/../../libacfutils" ABSOLUTE)
endif()

set(GLEW_PREFIX "${LIBACFUTILS}/glew/glew-1.13.0-${PLAT_LONG}/install")
set(OPENAL_PREFIX "${LIBACFUTILS}/openal-soft/openal-soft-1.21.0-${PLAT_LONG}/build/install")
set(CAIRO_PREFIX "${LIBACFUTILS}/cairo/cairo-${PLAT_LONG}")
set(PIXMAN_PREFIX "${LIBACFUTILS}/cairo/pixman-${PLAT_LONG}")
set(FREETYPE_PREFIX "${LIBACFUTILS}/freetype/freetype-${PLAT_LONG}")
set(PCRE2_PREFIX "${LIBACFUTILS}/pcre2/pcre2-${PLAT_LONG}")
set(CGLM_PREFIX "${LIBACFUTILS}/cglm/cglm-0.7.9")
set(OPUSFILE_PREFIX "${LIBACFUTILS}/opus/opusfile-${PLAT_LONG}")
set(LIBOGG_PREFIX "${LIBACFUTILS}/opus/libogg-${PLAT_LONG}/install")
set(ICONV_PREFIX "${LIBACFUTILS}/libiconv/libiconv-${PLAT_LONG}")
set(LIBPNG_PREFIX "${LIBACFUTILS}/libpng/libpng-${PLAT_LONG}")
set(CURL_PREFIX "${LIBACFUTILS}/curl/libcurl-${PLAT_LONG}")
set(OPENSSL_PREFIX "${LIBACFUTILS}/ssl/openssl-${PLAT_LONG}")

# ------------------------------------------------------------------------------
# Self-Healing Submodule Initialization (ImgWindow & ImGee)
# ------------------------------------------------------------------------------
find_package(Git QUIET)
if(GIT_FOUND)
	set(_IMGWINDOW_CHECK_DIR "${CMAKE_CURRENT_SOURCE_DIR}/ImgWindow")
	set(_GIT_REPO_ROOT "")
	if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/../.git")
		get_filename_component(_GIT_REPO_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/.." ABSOLUTE)
	endif()

	if(_GIT_REPO_ROOT AND NOT EXISTS "${_IMGWINDOW_CHECK_DIR}/ImgWindow.h")
		message(STATUS "[ImgWindow] Submodule missing -- initializing recursively...")
		execute_process(
			COMMAND "${GIT_EXECUTABLE}" submodule update --init --recursive
			WORKING_DIRECTORY "${_GIT_REPO_ROOT}"
			RESULT_VARIABLE _GIT_SUBMOD_RESULT
		)
		if(NOT _GIT_SUBMOD_RESULT EQUAL "0")
			message(WARNING "[ImgWindow] Automatic submodule update failed. Please run 'git submodule update --init --recursive' manually.")
		else()
			message(STATUS "[ImgWindow] Submodules successfully initialized!")
		endif()
	elseif(EXISTS "${_IMGWINDOW_CHECK_DIR}/.git"
	       AND EXISTS "${_IMGWINDOW_CHECK_DIR}/.gitmodules"
	       AND NOT EXISTS "${_IMGWINDOW_CHECK_DIR}/contrib/ImGee/imgee.h")
		message(STATUS "[ImgWindow] contrib/ImGee submodule missing -- initializing recursively...")
		execute_process(
			COMMAND "${GIT_EXECUTABLE}" submodule update --init --recursive
			WORKING_DIRECTORY "${_IMGWINDOW_CHECK_DIR}"
			RESULT_VARIABLE _GIT_SUBMOD_RESULT
		)
		if(NOT _GIT_SUBMOD_RESULT EQUAL "0")
			message(WARNING "[ImgWindow] Automatic contrib/ImGee submodule update failed. Please run 'git -C \"${_IMGWINDOW_CHECK_DIR}\" submodule update --init --recursive' manually.")
		else()
			message(STATUS "[ImgWindow] contrib/ImGee submodule successfully initialized!")
		endif()
	endif()
endif()

set(SRC
	airdata.c
	dbg_gui.c
	dbg_log.c
	init_msg.c
	nd_alert.c
	rwy_key_tbl.c
	snd_sys.c
	text_rendering.c
	xraas2.c
	xraas_cfg.c
	../api/c/XRAAS_ND_msg_decode.c
	gui.cpp
	manual_window.cpp
	toast_overlay.cpp
	xp_img_window.cpp
	ImgWindow/ImgWindow.cpp
	ImgWindow/ImgFontAtlas.cpp
	imgui/imgui.cpp
	imgui/imgui_draw.cpp
	imgui/imgui_tables.cpp
	imgui/imgui_widgets.cpp
)

set(HDR
	airdata.h
	dbg_gui.h
	dbg_log.h
	gui.h
	gui_tooltips.h
	init_msg.h
	manual_window.h
	nd_alert.h
	rwy_key_tbl.h
	snd_sys.h
	text_rendering.h
	toast_overlay.h
	xp_img_window.h
	xraas2.h
	xraas_cfg.h
	../api/c/XRAAS_ND_msg_decode.h
	ImgWindow/ImgWindow.h
	ImgWindow/ImgFontAtlas.h
	ImgWindow/SystemGL.h
)

set(ALL_SRC ${SRC} ${HDR})
list(SORT ALL_SRC)

if(APPLE)
	add_executable(xraas2 ${ALL_SRC})
else()
	add_library(xraas2 SHARED ${ALL_SRC})
endif()

target_include_directories(xraas2 PRIVATE
	"${CMAKE_CURRENT_SOURCE_DIR}"
	"${CMAKE_CURRENT_SOURCE_DIR}/ImgWindow"
	"${CMAKE_CURRENT_SOURCE_DIR}/imgui"
	"${CMAKE_CURRENT_SOURCE_DIR}/font"
	"${CMAKE_CURRENT_SOURCE_DIR}/../acf_apis"
	"${LIBACFUTILS}/src"
	"${LIBACFUTILS}/SDK/CHeaders/XPLM"
	"${LIBACFUTILS}/SDK/CHeaders/Widgets"
	"${LIBACFUTILS}/SDK"
	"${OPENAL_PREFIX}/include/AL"
	"${LIBACFUTILS}/OpenAL/include"
	"${CAIRO_PREFIX}/include/cairo"
	"${FREETYPE_PREFIX}/include/freetype2"
	"${GLEW_PREFIX}/include"
	"${CGLM_PREFIX}/include"
	"${PCRE2_PREFIX}/include"
	"${ICONV_PREFIX}/include"
)

# Compiler flags
set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -std=c11 -Wall -Wextra -Wunused-result -fvisibility=hidden")
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -std=c++17 -fvisibility=hidden")
if(APPLE)
	set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -arch x86_64 -arch arm64 -Wno-deprecated")
	set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -arch x86_64 -arch arm64 -Wno-deprecated")
else()
	set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -Wno-format-truncation -Wno-cast-function-type -Wno-stringop-overflow -Wno-missing-field-initializers")
endif()

# Git tag version (use WORKING_DIRECTORY so out-of-source builds resolve tags)
execute_process(
	COMMAND git describe --abbrev=0 --tags
	WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
	OUTPUT_VARIABLE XRAAS2_BUILD_VERSION
	OUTPUT_STRIP_TRAILING_WHITESPACE
)
if("${XRAAS2_BUILD_VERSION}" STREQUAL "")
	set(XRAAS2_BUILD_VERSION "dev")
endif()

# Defines
target_compile_definitions(xraas2 PRIVATE
	_GNU_SOURCE
	DEBUG
	_FILE_OFFSET_BITS=64
	_USE_MATH_DEFINES
	GLEW_BUILD=GLEW_STATIC
	GLEW_MX
	PCRE2_CODE_UNIT_WIDTH=8
	PCRE2_STATIC
	XPLM200=1
	XPLM210=1
	XPLM300=1
	XPLM301=1
	XPLM303=1
	XPLM400=1
	XPLM411=1
	XPLM420=1
	IMGWINDOW_USE_PANEL_GRAPHICS=1
	IMGWINDOW_ENABLE_FONTAWESOME=1
	IMGWINDOW_ENABLE_STANDARD_FONTS=1
	ACF_TYPE=${ACF_TYPE}
	COPYRIGHT_YEAR="${COPYRIGHT_YEAR}"
	XRAAS2_BUILD_VERSION="${XRAAS2_BUILD_VERSION}"
)

if(XRAAS_EMBED)
	target_compile_definitions(xraas2 PRIVATE XRAAS_IS_EMBEDDED)
endif()

if(APPLE)
	target_compile_definitions(xraas2 PRIVATE APL=1 IBM=0 LIN=0 TARGET_OS_MAC=1 LACF_GLEW_USE_NATIVE_TLS=0 IMGUI_ENABLE_OSX_DEFAULT_CLIPBOARD_FUNCTIONS)
elseif(WIN32)
	target_compile_definitions(xraas2 PRIVATE APL=0 IBM=1 LIN=0 _WIN32_WINNT=0x0600)
else()
	target_compile_definitions(xraas2 PRIVATE APL=0 IBM=0 LIN=1)
endif()

# Linking
link_libraries(m)
set(LIBACFUTILS_LIBRARY "${LIBACFUTILS}/qmake/${PLAT_SHORT}/libacfutils.a")
set(CAIRO_LIBRARY "${CAIRO_PREFIX}/lib/libcairo.a")
set(PIXMAN_LIBRARY "${PIXMAN_PREFIX}/lib/libpixman-1.a")
set(FREETYPE_LIBRARY "${FREETYPE_PREFIX}/lib/libfreetype.a")
set(LIBPNG_LIBRARY "${LIBPNG_PREFIX}/lib/libpng16.a")
set(ZLIB_LIBRARY "${LIBACFUTILS}/zlib/zlib-${PLAT_LONG}/lib/libz.a")
set(PCRE2_LIBRARY "${PCRE2_PREFIX}/lib/libpcre2-8.a")
set(OPUSFILE_LIBRARY "${OPUSFILE_PREFIX}/lib/libopusfile.a")
set(OPUS_LIBRARY "${LIBACFUTILS}/opus/opus-${PLAT_LONG}/lib/libopus.a")
set(OGG_LIBRARY "${LIBOGG_PREFIX}/lib/libogg.a")
set(ICONV_LIBRARY "${ICONV_PREFIX}/lib/libiconv.a")
set(LZMA_LIBRARY "${LIBACFUTILS}/lzma/qmake/${PLAT_LONG}/liblzma.a")
set(CURL_LIBRARY "${CURL_PREFIX}/lib/libcurl.a")
set(OPENSSL_LIBRARY "${OPENSSL_PREFIX}/lib/libssl.a")
set(CRYPTO_LIBRARY "${OPENSSL_PREFIX}/lib/libcrypto.a")
if(WIN32)
	set(OPENAL_LIBRARY "${OPENAL_PREFIX}/lib/libOpenAL32.a")
	set(GLEW_LIBRARY "${GLEW_PREFIX}/lib/libglew32mx.a")
elseif(APPLE)
	set(OPENAL_LIBRARY "${OPENAL_PREFIX}/lib/libopenal.a")
	set(GLEW_LIBRARY "${GLEW_PREFIX}/lib/libGLEWmx.a")
else()
	set(OPENAL_LIBRARY "${OPENAL_PREFIX}/lib/libopenal.a")
	set(GLEW_LIBRARY "${GLEW_PREFIX}/lib64/libGLEWmx.a")
endif()

if(APPLE)
	find_library(XPLM_FRAMEWORK XPLM "${LIBACFUTILS}/SDK/Libraries/Mac")
	find_library(XPWIDGETS_FRAMEWORK XPWidgets "${LIBACFUTILS}/SDK/Libraries/Mac")
	find_library(OPENGL_FRAMEWORK OpenGL)
	find_library(OPENAL_FRAMEWORK OpenAL)
	find_library(COREAUDIO_FRAMEWORK CoreAudio)
	find_library(AUDIOUNIT_FRAMEWORK AudioUnit)
	find_library(COREFOUNDATION_FRAMEWORK CoreFoundation)
	find_library(APPLICATION_SERVICES_FRAMEWORK ApplicationServices)
	find_library(SYSTEM_CONFIGURATION_FRAMEWORK SystemConfiguration)
	set(EXTRA_PLATFORM_LIBS
		${XPLM_FRAMEWORK}
		${XPWIDGETS_FRAMEWORK}
		${OPENGL_FRAMEWORK}
		${OPENAL_FRAMEWORK}
		${COREAUDIO_FRAMEWORK}
		${AUDIOUNIT_FRAMEWORK}
		${COREFOUNDATION_FRAMEWORK}
		${APPLICATION_SERVICES_FRAMEWORK}
		${SYSTEM_CONFIGURATION_FRAMEWORK}
	)
elseif(WIN32)
	find_library(XPLM_LIBRARY XPLM_64 "${LIBACFUTILS}/SDK/Libraries/Win")
	find_library(XPWIDGETS_LIBRARY XPWidgets_64 "${LIBACFUTILS}/SDK/Libraries/Win")
	set(EXTRA_PLATFORM_LIBS
		${XPLM_LIBRARY}
		${XPWIDGETS_LIBRARY}
		"-lglu32"
		"-lopengl32"
		"-lgdi32"
		"-lole32"
		"-lws2_32"
		"-lwinmm"
		"-ldbghelp"
		"-lpsapi"
		"-lbcrypt"
		"-lcrypt32"
		"-lpthread"
	)
else()
	set(EXTRA_PLATFORM_LIBS "")
endif()

target_link_libraries(xraas2
	${LIBACFUTILS_LIBRARY}
	${CAIRO_LIBRARY}
	${PIXMAN_LIBRARY}
	${FREETYPE_LIBRARY}
	${LIBPNG_LIBRARY}
	${GLEW_LIBRARY}
	${OPENAL_LIBRARY}
	${OPUSFILE_LIBRARY}
	${OPUS_LIBRARY}
	${OGG_LIBRARY}
	${PCRE2_LIBRARY}
	${CURL_LIBRARY}
	${OPENSSL_LIBRARY}
	${CRYPTO_LIBRARY}
	${ICONV_LIBRARY}
	${ZLIB_LIBRARY}
	${LZMA_LIBRARY}
	${EXTRA_PLATFORM_LIBS}
)

set_target_properties(xraas2 PROPERTIES
	PREFIX ""
	SUFFIX ""
	LINKER_LANGUAGE CXX
	RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/../${PLUGIN_BIN_OUTDIR}"
	LIBRARY_OUTPUT_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/../${PLUGIN_BIN_OUTDIR}"
	OUTPUT_NAME "X-RAAS2.xpl"
)

if(APPLE)
	set_target_properties(xraas2 PROPERTIES LINK_FLAGS
		"${CMAKE_SHARED_LINKER_FLAGS} -fvisibility=hidden -bundle -arch x86_64 -arch arm64")
elseif(WIN32)
	set_target_properties(xraas2 PROPERTIES LINK_FLAGS
		"${CMAKE_SHARED_LINKER_FLAGS} -undefined_warning -fvisibility=hidden -static-libgcc -static-libstdc++")
else()
	set_target_properties(xraas2 PROPERTIES LINK_FLAGS
		"${CMAKE_SHARED_LINKER_FLAGS} -rdynamic -nodefaultlibs -undefined_warning -fPIC -fvisibility=hidden -static-libgcc -static-libstdc++")
endif()
