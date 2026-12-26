#!/bin/bash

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

# Copyright 2022 Saso Kiselkov. All rights reserved.

#########################################################################
# Host folders         | Internal docker folders
# ---------------------|---------------------
# ../projets/          | /xpl_dev/
# ├── libacfutils/     | ├── libacfutils/
# └── X-RAAS2-xp12/    | └── X-RAAS2-xp12/

PROJECT_PATH='X-RAAS2-xp12'
#########################################################################

CMAKE_OPTS_COMMON="-DCMAKE_BUILD_TYPE=Release"

embed=OFF
embed_suffix=''
acf_type=0
full=''
nodoc=no

while getopts "fdeht:" opt; do
	case "$opt" in
	f)
		if [[ $(uname) = "Darwin" ]]; then
			full=1
		else
			echo "Option ignored when compiling from linux host"
		fi
		;;
	d)
		nodoc=yes
		;;
	e)
		embed=ON
		embed_suffix="_embed"
		;;
	t)
		case "$OPTARG" in
			FF_A320)
				acf_type=1
				embed_suffix=""
				;;
			*)
				echo "Invalid aircraft type." \
				    "Try \"$0 -h\" for help" >&2
				exit 1
				;;
		esac
		embed=ON
		;;
	h)
		cat << EOF
Usage: $0 [-fdeh] [-t <acf_type>]
Options:
	-f : (macOS-only) Cross-compile to linux and windows
		using the docker image provided by docker-compose.yml.
		See README-docker.md for more information.
	-d : Continue even if the documentation build failed.
	-e : Build an embeddable version of X-RAAS.
	-t <acf_type>: Build an embeddable version for a specific aircraft:
	   *) FF_A320 : FlightFactor Airbus A320-200.
	-h : Show this help screen and exit.
EOF
		exit
		;;
	*)
		echo "Try \"$0 -h\" for help." >&2
		exit 1
		;;
	esac
done

if [[ "$#" -ge $OPTIND ]]; then
	echo "Too many arguments. Try \"$0 -h\" for help" >&2
	exit 1
fi

set -e

HOST_OS="$(uname)"
if [[ "$HOST_OS" = "Darwin" ]]; then
	NCPU_COUNT=$(sysctl -n hw.ncpu 2>/dev/null || echo 1)
	NCPUS=$(( NCPU_COUNT + 1 ))
else
	NCPUS=$(( $(grep 'processor[[:space:]]\+:' /proc/cpuinfo | wc -l) + 1 ))
fi

YEAR=$(date +%Y)
CMAKE_OPTS="$CMAKE_OPTS_COMMON -DXRAAS_EMBED=${embed} -DACF_TYPE=${acf_type} -DCOPYRIGHT_YEAR=${YEAR}"

case "$HOST_OS" in
Linux)
	rm -rf build-win build-lin
	cmake -S . -B build-win $CMAKE_OPTS \
	    -DCMAKE_TOOLCHAIN_FILE=src/XCompile.cmake \
	    -DHOST=x86_64-w64-mingw32
	cmake --build build-win -j"${NCPUS}"
	rm -f win_x64/libX-RAAS2.xpl.dll.a

	cmake -S . -B build-lin $CMAKE_OPTS
	cmake --build build-lin -j"${NCPUS}"

	x86_64-w64-mingw32-strip win_x64/X-RAAS2.xpl
	strip lin_x64/X-RAAS2.xpl
	mkdir -p "X-RAAS2${embed_suffix}"
	cp -r win_x64 lin_x64 "X-RAAS2${embed_suffix}/"
	;;
Darwin)
	rm -rf build-mac
	cmake -S . -B build-mac $CMAKE_OPTS -DCMAKE_OSX_DEPLOYMENT_TARGET=12.0
	cmake --build build-mac -j"${NCPUS}"
	strip -x mac_x64/X-RAAS2.xpl
	mkdir -p "X-RAAS2${embed_suffix}"
	cp -r mac_x64 "X-RAAS2${embed_suffix}/"
	;;
*)
	echo "Unsupported platform" >&2
	exit 1
	;;
esac

set +e

if [ "$full" ]; then
	docker compose run --rm win-lin-build bash -c 'cd '${PROJECT_PATH}' && ./build_xpl.sh "$@"' -- "$@"
fi
