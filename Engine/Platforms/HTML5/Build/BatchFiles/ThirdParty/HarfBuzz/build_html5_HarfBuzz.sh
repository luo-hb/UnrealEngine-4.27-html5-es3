#!/bin/bash
set -x -e

# Copyright 1998-2019 Epic Games, Inc. All Rights Reserved.

# NOTE: this script needs to be built from Engine/Platforms/HTML5/Build/BatchFiles/Build_All_HTML5_libs.sh


HARFBUZZ_HTML5=$(pwd)
HARFBUZZ_VERSION='harfbuzz-2.4.0'
HARFBUZZ_HTML5_SRC="$UE4_TPS_SRC/HarfBuzz/$HARFBUZZ_VERSION/BuildForUE"
HARFBUZZ_HTML5_DST="$HTML5_TPS_LIBS/HarfBuzz/$HARFBUZZ_VERSION"


# local destination
if [ ! -d "$HARFBUZZ_HTML5_DST/lib-$UE_EMVER_LIBPATH" ]; then
	mkdir -p "$HARFBUZZ_HTML5_DST/lib-$UE_EMVER_LIBPATH"
fi


# ----------------------------------------
# CMakeLists.txt modifications -- need to nuke some more "test" code
if [ ! -e "$HARFBUZZ_HTML5_SRC/CMakeLists.txt.save" ]; then
	mv "$HARFBUZZ_HTML5_SRC/CMakeLists.txt" "$HARFBUZZ_HTML5_SRC/CMakeLists.txt.save"
fi
REMOVE_MORE_ITEMS='# seems there are more test files that needs to be filtered out...
list(REMOVE_ITEM HARFBUZZ_SRC_FILES
	"\${CMAKE_CURRENT_SOURCE_DIR}/../src/dump-indic-data.cc"
	"\${CMAKE_CURRENT_SOURCE_DIR}/../src/dump-khmer-data.cc"
	"\${CMAKE_CURRENT_SOURCE_DIR}/../src/dump-myanmar-data.cc"
	"\${CMAKE_CURRENT_SOURCE_DIR}/../src/dump-use-data.cc"
	"\${CMAKE_CURRENT_SOURCE_DIR}/../src/test-iter.cc"
	"\${CMAKE_CURRENT_SOURCE_DIR}/../src/test-unicode-ranges.cc"
	)

'
cat "$HARFBUZZ_HTML5_SRC/CMakeLists.txt.save" | perl -0p -e "s!(# Include)!$REMOVE_MORE_ITEMS\1!" > "$HARFBUZZ_HTML5_SRC/CMakeLists.txt"


# ----------------------------------------
# patch more files
hbsubsetcff1_cpp="$UE4_TPS_SRC/HarfBuzz/harfbuzz-2.4.0/src/hb-subset-cff1.cc"
if [ ! -e "$hbsubsetcff1_cpp.save" ]; then
	mv "$hbsubsetcff1_cpp" "$hbsubsetcff1_cpp.save"
fi
cat "$hbsubsetcff1_cpp.save" | perl -0p -e "s/(unsigned int  size0, size1, supp_size)/\1 [[maybe_unused]]/g" > "$hbsubsetcff1_cpp"

hbft_cpp="$UE4_TPS_SRC/HarfBuzz/harfbuzz-2.4.0/src/hb-ft.cc"
if [ ! -e "$hbft_cpp.save" ]; then
	mv "$hbft_cpp" "$hbft_cpp.save"
fi

# https://github.com/harfbuzz/harfbuzz/pull/3859
# (fix for '-Wcast-function-type-strict' error)

FROM_1='hb_ft_face_finalize \(FT_Face ft_face\)([\r\n]+)\{'
TO_1='hb_ft_face_finalize (void *arg)
{
  FT_Face ft_face = (FT_Face) arg;'

FROM_2='ft_face->generic.finalizer = \(FT_Generic_Finalizer\) hb_ft_face_finalize;'
TO_2='ft_face->generic.finalizer = hb_ft_face_finalize;'

FROM_3='_release_blob \(FT_Face ft_face\)([\r\n]+)\{'
TO_3='_release_blob (void *arg)
{
  FT_Face ft_face = (FT_Face) arg;'

FROM_4='ft_face->generic.finalizer = \(FT_Generic_Finalizer\) _release_blob;'
TO_4='ft_face->generic.finalizer = _release_blob;'
  
cat "$hbft_cpp.save" \
	| perl -0777 -p -e "s/${FROM_1}/${TO_1}/" \
	| perl -0777 -p -e "s/${FROM_2}/${TO_2}/" \
	| perl -0777 -p -e "s/${FROM_3}/${TO_3}/" \
	| perl -0777 -p -e "s/${FROM_4}/${TO_4}/" \
	> "$hbft_cpp"

# ----------------------------------------

build_via_cmake()
{
	SUFFIX=_O$OLEVEL
	OPTIMIZATION=-O$OLEVEL
	# ----------------------------------------
	rm -rf BUILD$SUFFIX
	mkdir BUILD$SUFFIX
	cd BUILD$SUFFIX
	# ----------------------------------------
#	TYPE=${type^^} # OSX-bash doesn't like this
	TYPE=`echo $type | tr "[:lower:]" "[:upper:]"`
	if [ $TYPE == "DEBUG" ]; then
		DBGFLAG=_DEBUG
	else
		DBGFLAG=NDEBUG
	fi
	EMFLAGS="$UE_EMFLAGS -Wno-bitwise-instead-of-logical -Wno-nontrivial-memcall"
	# ----------------------------------------
	emcmake cmake -G "$EM_CMAKE_GEN_TYPE" \
		-DCMAKE_POLICY_VERSION_MINIMUM=3.5 \
		-DUSE_INTEL_ATOMIC_PRIMITIVES=ON \
		-DEMSCRIPTEN_GENERATE_BITCODE_STATIC_LIBRARIES=$UE_USE_BITECODE \
		-DCMAKE_BUILD_TYPE=$type \
		-DCMAKE_CXX_FLAGS="-std=c++11 -DU_DISABLE_VERSION_SUFFIX=0" \
		-DCMAKE_C_FLAGS_$TYPE="$OPTIMIZATION -D$DBGFLAG $EMFLAGS" \
		-DCMAKE_CXX_FLAGS_$TYPE="$OPTIMIZATION -D$DBGFLAG $EMFLAGS" \
		"$HARFBUZZ_HTML5_SRC" 2>&1 | tee zzz_configure.log
	cmake --build . -- harfbuzz -j 1 VERBOSE=1 2>&1 | tee zzz_build.log
	# ----------------------------------------
	if [ $OLEVEL == 0 ]; then
		SUFFIX=
	fi
	cp ../libharfbuzz.$UE_LIB_EXT "$HARFBUZZ_HTML5_DST"/lib-$UE_EMVER_LIBPATH/libharfbuzz${SUFFIX}.$UE_LIB_EXT
	cd ..
}

if [ "$USE_INTERMEDIATE_PATH" == "1" ]; then
	mkdir -p "$HOME/$UE_EMVER_LIBPATH/$HARFBUZZ_VERSION"
	cd "$HOME/$UE_EMVER_LIBPATH/$HARFBUZZ_VERSION"
fi
#type=Debug;       OLEVEL=0;  build_via_cmake
#type=Release;     OLEVEL=2;  build_via_cmake
type=Release;     OLEVEL=3;  build_via_cmake
#type=MinSizeRel;  OLEVEL=z;  build_via_cmake
ls -l "$HARFBUZZ_HTML5_DST/lib-$UE_EMVER_LIBPATH"

