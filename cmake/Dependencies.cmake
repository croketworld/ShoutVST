# Every dependency is pinned to one version and checked by its hash or commit.
# To build from local copies, pass -DFETCHCONTENT_SOURCE_DIR_<NAME>=<folder>.
include(FetchContent)

# SOURCE_SUBDIR points to a folder without CMakeLists.txt: the sources are only
# downloaded, and the files in this folder say how to build them.
FetchContent_Declare(lame
  URL https://downloads.sourceforge.net/project/lame/lame/4.1/lame-4.1.tar.gz
  URL_HASH SHA256=9e429838b6f7d222c1c8b13aba22adf51a3dbb5e85ef835a1a9dc3d17967bb11
  SOURCE_SUBDIR none)
FetchContent_Declare(shout
  URL https://downloads.xiph.org/releases/libshout/libshout-2.4.6.tar.gz
  URL_HASH SHA256=39cbd4f0efdfddc9755d88217e47f8f2d7108fa767f9d58a2ba26a16d8f7c910
  SOURCE_SUBDIR none)
FetchContent_Declare(ogg
  GIT_REPOSITORY https://github.com/xiph/ogg.git
  GIT_TAG be05b13e98b048f0b5a0f5fa8ce514d56db5f822 # v1.3.6
  SOURCE_SUBDIR none)
FetchContent_Declare(vorbis
  GIT_REPOSITORY https://github.com/xiph/vorbis.git
  GIT_TAG 0657aee69dec8508a0011f47f3b69d7538e9d262 # v1.3.7
  SOURCE_SUBDIR none)
FetchContent_MakeAvailable(lame shout ogg vorbis)

if(CRKWSHOUT_TESTS)
  FetchContent_Declare(doctest
    GIT_REPOSITORY https://github.com/doctest/doctest.git
    GIT_TAG 2d0a9359a60c51affe2a9bebb1be1dca47868151 # v2.5.3
    SOURCE_SUBDIR none)
  FetchContent_MakeAvailable(doctest)
endif()

if(CRKWSHOUT_PLUGIN)
  FetchContent_Declare(vst3sdk
    GIT_REPOSITORY https://github.com/steinbergmedia/vst3sdk.git
    GIT_TAG 3cdf9ca5d1f5b1b21e0a86832aa4abe55607bd96 # v3.8.1_build_84
    GIT_SUBMODULES base cmake pluginterfaces public.sdk vstgui4
    SOURCE_SUBDIR none)
  FetchContent_MakeAvailable(vst3sdk)
endif()

# Third-party code is not ours to clean up: its warnings are silenced.
function(crkwshout_third_party target)
  if(MSVC)
    target_compile_options(${target} PRIVATE /W0)
    target_compile_definitions(${target} PRIVATE _CRT_SECURE_NO_WARNINGS _CRT_NONSTDC_NO_WARNINGS _WINSOCK_DEPRECATED_NO_WARNINGS)
  else()
    target_compile_options(${target} PRIVATE -w)
  endif()
endfunction()

# Our own code builds without a single warning.
function(crkwshout_own_code target)
  if(MSVC)
    target_compile_options(${target} PRIVATE /W4 /WX /utf-8 /permissive-)
  else()
    target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic -Werror)
  endif()
endfunction()

# The headers of the SDK do not follow our warnings. Other compilers know it
# because the SDK is added as SYSTEM.
function(crkwshout_quiet_sdk_headers target)
  if(MSVC)
    target_compile_options(${target} PRIVATE /external:anglebrackets /external:W0 /utf-8)
  endif()
endfunction()