cmake_minimum_required(VERSION 3.24)
if(POLICY CMP0184)
  cmake_policy(SET CMP0184 NEW) # MSVC_RUNTIME_CHECKS property
endif()
project(black_loader VERSION 3.0.0 LANGUAGES C CXX) # the release number (About box, first log line); a 4th part for a fix release
if(PROJECT_VERSION_TWEAK STREQUAL "")
  set(NGB_VERSION_TWEAK 0)
else()
  set(NGB_VERSION_TWEAK ${PROJECT_VERSION_TWEAK})
endif()
set(NGB_VERSION_STRING "3.0.0-NxD1.1.0") # 3.0.0 base + backported fixes from NINJA x DOA 1.1.0 (<= 15 chars for drawwarm cache header)

if(NOT CMAKE_SIZEOF_VOID_P EQUAL 4)
  message(FATAL_ERROR "The loader must be 32-bit: configure with -A Win32 (or use the 'win32' preset).")
endif()
if(NOT MSVC)
  message(FATAL_ERROR "MSVC (cl or clang-cl) is required: the loader uses MSVC x86 inline asm and linker options.")
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

# The version block in each program's Properties > Details (version.rc.in): product, version, description.
function(ngb_version_info target type desc file)
  set(NGB_RC_TYPE ${type})
  set(NGB_RC_DESC "${desc}")
  set(NGB_RC_FILE "${file}")
  set(NGB_RC_INTERNAL ${target})
  configure_file("${CMAKE_CURRENT_SOURCE_DIR}/version.rc.in" "${CMAKE_CURRENT_BINARY_DIR}/version_${target}.rc" @ONLY)
  target_sources(${target} PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/version_${target}.rc")
endfunction()

# blackrt.dll: XBE loader, HLE kernel, hooks. Everything that is real code lives here.
add_library(blackrt SHARED
  src/main.cpp
  src/log.cpp
  src/xbe.cpp
  src/image.cpp
  src/xthread.cpp
  src/hooks.cpp
  src/games/black/timing.cpp
  src/game_load.cpp
  src/games/black/fov.cpp
  src/games/ngb/ngb_aspect.cpp
  src/games/ngb/ngb_music51.cpp
  src/games/ngb/ngb_exitmenu.cpp
  src/games/ng04/ng04_exitmenu.cpp
  src/games/ninja_gaiden/ngb_livedash.cpp
  src/games/ninja_gaiden/ngb_cpu_textures.cpp
  src/games/ninja_gaiden/ngb_sound_boot.cpp
  src/games/black/fe/calls.cpp
  src/games/black/fe/vars.cpp
  src/games/black/fe/pc_settings.cpp
  src/games/black/fe/apt.cpp
  src/games/black/fe/pages.cpp
  src/games/black/fe/bind_list.cpp
  src/games/black/fe/pause_ui.cpp
  src/games/black/input/mouselook.cpp
  src/games/black/input/autoaim.cpp
  src/games/black/input/bindings.cpp
  ../shared/keynames.cpp
  ../shared/sha256.cpp
  src/input/padkeys.cpp
  src/input/mouse.cpp
  src/games/black/input/movies.cpp
  src/audio/ep_surround.cpp
  src/audio/gp_effects.cpp
  src/audio/hrtf.cpp
  src/audio/reverb.cpp
  src/settings.cpp
  src/game_features.cpp
  src/code_patch.cpp
  src/frame_end.cpp
  src/title_update.cpp
  src/games/ninja_gaiden/xtex.cpp
  src/perf.cpp
  src/sha1.cpp
  src/kernel/ktable.cpp
  src/kernel/k_memory.cpp
  src/kernel/k_thread.cpp
  src/kernel/k_sync.cpp
  src/kernel/k_dpc.cpp
  src/kernel/k_file.cpp
  src/kernel/k_rtl.cpp
  src/kernel/k_misc.cpp
  src/kernel/k_ngb.cpp
  src/kernel/k_crypto.cpp
  src/kernel/k_nxdk.cpp
  src/mmio_decode.cpp
  src/nv2a_display.cpp
  src/usb_ohci.cpp
  src/dashboard.cpp
  src/net/online.cpp
  src/net/nvnet.cpp
  src/net/vnet.cpp
  src/net/dashfonts.cpp
  src/fiber.cpp
  src/kernel/k_content.cpp
  src/games/ngb/d3d_ngb.cpp
  src/d3d/dispatch.cpp
  src/d3d/device.cpp
  src/d3d/frame_clock.cpp
  src/d3d/display_refresh.cpp
  src/d3d/present_stats.cpp
  src/d3d/host.cpp
  src/d3d/apicount.cpp
  src/d3d/pushbuf.cpp
  src/d3d/draw.cpp
  src/d3d/formats.cpp
  src/d3d/resources.cpp
  src/d3d/texture.cpp
  src/d3d/vshader.cpp
  src/d3d/nv2a_vsh.cpp
  src/d3d/nv2a_psh.cpp
  src/d3d/pshader.cpp
  src/d3d/ffp_ps.cpp
  src/d3d/ffp_vs.cpp
  src/d3d/drawwarm.cpp
  src/d3d/shader_cache.cpp
  src/d3d/perfhud.cpp
  src/audio/dsound.cpp
  src/audio/output.cpp
  src/input/xinput.cpp
)
target_include_directories(blackrt PRIVATE src ../shared) # shared/: what the launcher reads too (known_xbes.inc)
target_compile_definitions(blackrt PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX _CRT_SECURE_NO_WARNINGS UNICODE _UNICODE
  BLACK_VERSION="${NGB_VERSION_STRING}")
target_compile_options(blackrt PRIVATE /W3 /utf-8 /EHsc)
target_link_libraries(blackrt PRIVATE ntdll bcrypt d3d9 d3dcompiler windowscodecs ole32 user32 gdi32 winmm dbghelp advapi32 shell32 pdh dxgi psapi ws2_32 iphlpapi)

# SDL3 (zlib licence), linked statically, only its gamepad side: the controllers XInput does not see (DualShock 3/4,
# DualSense, Switch Pro and Joy-Con, DirectInput pads and adapters; input/sdlpad.cpp). NGB_SDL3_DIR: an unpacked
# SDL3-3.4.18 to build from instead of downloading the release.
set(NGB_SDL3_DIR "" CACHE PATH "SDL3 source tree (empty: download SDL3 3.4.18)")
if(NGB_SDL3_DIR)
  set(FETCHCONTENT_SOURCE_DIR_SDL3 "${NGB_SDL3_DIR}")
endif()
foreach(_off SDL_SHARED SDL_TEST_LIBRARY SDL_TESTS SDL_EXAMPLES SDL_INSTALL SDL_AUDIO SDL_VIDEO SDL_GPU SDL_RENDER
             SDL_CAMERA SDL_DIALOG SDL_TRAY SDL_POWER)
  set(${_off} OFF CACHE BOOL "" FORCE)
endforeach()
set(SDL_STATIC ON CACHE BOOL "" FORCE)
include(FetchContent)
FetchContent_Declare(SDL3
  URL https://github.com/libsdl-org/SDL/releases/download/release-3.4.18/SDL3-3.4.18.tar.gz
  URL_HASH SHA256=9c75cf16330322c217dedd2e0609f1124f1b54b8633e763467b4684d0f4334a3
  EXCLUDE_FROM_ALL)
FetchContent_MakeAvailable(SDL3)
target_sources(blackrt PRIVATE src/input/sdlpad.cpp)
target_link_libraries(blackrt PRIVATE SDL3::SDL3-static)
# Xbox SEH handlers run through the same fs:[0] chain; no SafeSEH tables anywhere in the process.
ngb_version_info(blackrt VFT_DLL "Ninja Gaiden Black runtime" "blackrt.dll")
target_link_options(blackrt PRIVATE /SAFESEH:NO /MAP) # blackrt.map: port addresses in crash logs -> functions

# black.exe: tiny stub with no CRT. Linked at 0x10000 with a large BSS so its own image owns the
# XBE's address range (0x10000-0x587a40) before Windows can place heaps or stacks there.
# blackrt.dll then maps the XBE over this image (headers included) and never returns.
# A Windows-subsystem program: no console window; started from a command prompt it attaches to that one (main.cpp).
# Two game programs from the one stub, each named after its game (the user, 2026-11-18; before: one
# "Ninja Gaiden Black Any.exe" for both): Ninja Gaiden Black.exe (NGB_GAME=1) and Ninja Gaiden.exe (2004, NGB_GAME=2).
# Either runs either game given on the command line; started without one, each looks for its own (main.cpp).
# PORT_ICON: the programs' icon (icon group 1, also the windows'): the Dragon Sword from the game's weapons page,
# launcher/art/icon.ico, in the repository and the release at the user's decision (2026-10-22; CLAUDE.md, README
# Legal). Another .ico can be given; empty builds without an icon.
set(PORT_ICON "${CMAKE_CURRENT_SOURCE_DIR}/../launcher/art/icon.ico" CACHE FILEPATH "the programs' .ico; empty: no icon")
if(PORT_ICON AND EXISTS "${PORT_ICON}")
  file(TO_CMAKE_PATH "${PORT_ICON}" _port_icon)
  file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/port_icon.rc" "1 ICON \"${_port_icon}\"\n")
endif()
function(ngb_game_program target game name desc)
  add_executable(${target} stub/stub.c)
  set_target_properties(${target} PROPERTIES OUTPUT_NAME "${name}")
  target_compile_definitions(${target} PRIVATE NGB_GAME=${game})
  if(PORT_ICON AND EXISTS "${PORT_ICON}")
    target_sources(${target} PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/port_icon.rc")
  endif()
  ngb_version_info(${target} VFT_APP "${desc}" "${name}.exe")
  target_link_libraries(${target} PRIVATE blackrt kernel32)
  set_property(TARGET ${target} PROPERTY MSVC_RUNTIME_CHECKS "")
  target_compile_options(${target} PRIVATE /GS- /Gs999999)
  # /NXCOMPAT (DEP): the Xbox code only runs from memory blackrt.dll makes executable itself (the image range in
  # image.cpp, contiguous RAM in k_memory.cpp, thunk pages). The embedded manifest is the linker's default (asInvoker
  # only). Both make the exe look less like a packed program to anti-virus models (release repo issue #6).
  target_link_options(${target} PRIVATE
    /BASE:0x10000 /FIXED /DYNAMICBASE:NO /NXCOMPAT /SAFESEH:NO /LARGEADDRESSAWARE
    /NODEFAULTLIB /ENTRY:StubEntry /SUBSYSTEM:WINDOWS /MANIFEST:EMBED /MANIFESTUAC:"level='asInvoker' uiAccess='false'"
    /INCREMENTAL:NO)
endfunction()
ngb_game_program(black 1 "Ninja Gaiden Black" "Ninja Gaiden Black")
ngb_game_program(ng04 2 "Ninja Gaiden" "Ninja Gaiden (2004)")

# The launcher (project/docs/08): installs and starts the game, display / graphics card / controls / saves.
add_executable(launcher WIN32 ../launcher/src/main.cpp ../launcher/src/strings.cpp ../launcher/src/install.cpp
  ../launcher/src/saves.cpp ../launcher/src/keys.cpp ../shared/keynames.cpp ../shared/sha256.cpp
  ../launcher/src/launcher.rc)
target_include_directories(launcher PRIVATE ../shared) # known_xbes.inc, padlayout.h, keynames: what the loader reads too
# Tests of the code the loader and the launcher share, run by every build (a failure fails it; docs/34): the key names
# and the layout (tests/shared_tests.cpp). Not packed.
add_executable(shared_tests ../tests/shared_tests.cpp ../shared/keynames.cpp ../shared/sha256.cpp)
target_link_libraries(shared_tests PRIVATE bcrypt)
target_include_directories(shared_tests PRIVATE ../shared)
target_compile_options(shared_tests PRIVATE /W3 /utf-8 /EHsc)
add_custom_command(TARGET shared_tests POST_BUILD COMMAND shared_tests COMMENT "shared tests")
add_dependencies(launcher shared_tests)
set_target_properties(launcher PROPERTIES OUTPUT_NAME "Ninja Gaiden Black&2004 PC Launcher") # the user's name, 2026-11-18
ngb_version_info(launcher VFT_APP "Ninja Gaiden Black & 2004 PC Launcher" "Ninja Gaiden Black&2004 PC Launcher.exe")
target_compile_definitions(launcher PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX _CRT_SECURE_NO_WARNINGS _WIN32_WINNT=0x0A00 WINVER=0x0A00
  GAME_VERSION="${NGB_VERSION_STRING}") # the game program's release number, for the About page
target_compile_options(launcher PRIVATE /W3 /utf-8 /EHsc)
target_link_libraries(launcher PRIVATE d2d1 dwrite windowscodecs ole32 shell32 user32 advapi32 bcrypt dxgi ws2_32 iphlpapi)

# The Hurricane patches (xdelta3 / VCDIFF with LZMA secondary compression) applied by the launcher itself
# (launcher/src/patch.cpp): xdelta3's library (GPLv2, as this project) and liblzma (xz, 0BSD), both linked statically.
set(XZ_TOOL_XZ OFF CACHE BOOL "" FORCE)
set(XZ_TOOL_XZDEC OFF CACHE BOOL "" FORCE)
set(XZ_TOOL_LZMADEC OFF CACHE BOOL "" FORCE)
set(XZ_TOOL_LZMAINFO OFF CACHE BOOL "" FORCE)
set(XZ_TOOL_SCRIPTS OFF CACHE BOOL "" FORCE)
set(XZ_DOC OFF CACHE BOOL "" FORCE)
set(XZ_NLS OFF CACHE BOOL "" FORCE)
FetchContent_Declare(xz
  URL https://github.com/tukaani-project/xz/releases/download/v5.8.1/xz-5.8.1.tar.gz
  URL_HASH SHA256=507825b599356c10dca1cd720c9d0d0c9d5400b9de300af00e4d1ea150795543
  EXCLUDE_FROM_ALL)
set(_ngb_shared ${BUILD_SHARED_LIBS})
set(BUILD_SHARED_LIBS OFF)
FetchContent_MakeAvailable(xz)
set(BUILD_SHARED_LIBS ${_ngb_shared})
FetchContent_Declare(xdelta3
  URL https://github.com/jmacd/xdelta-gpl/releases/download/v3.1.0/xdelta3-3.1.0.tar.gz
  URL_HASH SHA256=114543336ab6cee3764e3c03202701ef79d7e5e8e4863fe64811e4d9e61884dc)
FetchContent_GetProperties(xdelta3)
if(NOT xdelta3_POPULATED)
  FetchContent_Populate(xdelta3)
endif()
add_library(xdelta3 STATIC "${xdelta3_SOURCE_DIR}/xdelta3.c")
target_include_directories(xdelta3 PUBLIC "${xdelta3_SOURCE_DIR}" "${xz_SOURCE_DIR}/src/liblzma/api")
target_compile_definitions(xdelta3 PUBLIC SIZEOF_SIZE_T=4 SIZEOF_UNSIGNED_LONG_LONG=8 XD3_USE_LARGEFILE64=1
  SECONDARY_LZMA=1 SECONDARY_DJW=1 SECONDARY_FGK=1 LZMA_API_STATIC)
target_compile_options(xdelta3 PUBLIC "/FI${CMAKE_CURRENT_SOURCE_DIR}/../launcher/src/xdelta3_msvc.h")
target_compile_options(xdelta3 PRIVATE /W0)
target_link_libraries(xdelta3 PUBLIC liblzma)
target_sources(launcher PRIVATE ../launcher/src/patch.cpp)
target_link_libraries(launcher PRIVATE xdelta3)
option(NGB_PATCH_TEST "Build ngb_patch_test (tools/patch_test.cpp): the launcher's patching from the command line" OFF)
if(NGB_PATCH_TEST)
  add_executable(ngb_patch_test ../tools/patch_test.cpp ../launcher/src/patch.cpp)
  target_compile_definitions(ngb_patch_test PRIVATE UNICODE _UNICODE NOMINMAX)
  target_compile_options(ngb_patch_test PRIVATE /W3 /utf-8 /EHsc)
  target_link_libraries(ngb_patch_test PRIVATE xdelta3)
endif()
if(PORT_ICON AND EXISTS "${PORT_ICON}")
  target_sources(launcher PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/port_icon.rc") # the same icon as the game
endif()
