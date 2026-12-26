# The upstream SDL config targets Linux. Keep winpthreads and the libretro drivers.
if(MINGW)
  set(sd "${CMAKE_CURRENT_SOURCE_DIR}/deps/SDL/src")
  set(fix "${CMAKE_CURRENT_SOURCE_DIR}/../../shinki/mingw.h")
  set_source_files_properties(
    deps/SDL/src/cpuinfo/SDL_cpuinfo.c
    deps/SDL/src/events/SDL_quit.c
    deps/SDL/src/stdlib/SDL_string.c
    deps/SDL/src/stdlib/SDL_getenv.c
    PROPERTIES COMPILE_OPTIONS "-include;${fix}")
  # Winpthreads owns CRT setup and has no POSIX signal mask.
  set(thread "${sd}/thread/pthread/SDL_systhread.c")
  file(READ "${thread}" code)
  string(REPLACE "#ifndef __NACL__" "#if !defined(__NACL__) && !defined(_WIN32)" code "${code}")
  string(REPLACE "#if !defined(__NACL__)" "#if !defined(_WIN32) && !defined(__NACL__)" code "${code}")
  string(REPLACE "int SDL_SYS_CreateThread(SDL_Thread *thread)"
    "int SDL_SYS_CreateThread(SDL_Thread *thread, pfnSDL_CurrentBeginThread begin, pfnSDL_CurrentEndThread end)"
    code "${code}")
  file(CONFIGURE OUTPUT "${CMAKE_BINARY_DIR}/winpthread.c" CONTENT "@code@" @ONLY)
  set_source_files_properties("${thread}" PROPERTIES HEADER_FILE_ONLY TRUE)
  target_sources(sdl2 PRIVATE "${CMAKE_BINARY_DIR}/winpthread.c")
  set_source_files_properties("${CMAKE_BINARY_DIR}/winpthread.c" PROPERTIES INCLUDE_DIRECTORIES "${sd}/thread/pthread")
endif()
if(MINGW)
  target_sources(sdl2 PRIVATE deps/SDL/src/core/windows/SDL_windows.c)
  target_link_libraries(sdl2 ole32 uuid)
endif()

if(EMSCRIPTEN)
  set_source_files_properties(deps/SDL/src/cpuinfo/SDL_cpuinfo.c deps/SDL/src/thread/pthread/SDL_systhread.c
    PROPERTIES COMPILE_OPTIONS "-include;${CMAKE_CURRENT_SOURCE_DIR}/../../shinki/wasm.h")
endif()

if(CMAKE_SYSTEM_NAME STREQUAL "Darwin")
  # Use the same C decoders and libretro input as other desktop builds.
  # The pinned SDL otherwise references Apple ImageIO and MFi glue.
  target_compile_definitions(sdl2_image PRIVATE SDL_IMAGE_USE_COMMON_BACKEND)
  set_source_files_properties(deps/SDL/src/joystick/SDL_joystick.c
    PROPERTIES COMPILE_DEFINITIONS SDL_JOYSTICK_DISABLED)
  # Keep stdio paths supplied by Manager, without an NSBundle lookup.
  set_source_files_properties(deps/SDL/src/file/SDL_rwops.c
    PROPERTIES COMPILE_DEFINITIONS SDL_FILE_DISABLED)
endif()
