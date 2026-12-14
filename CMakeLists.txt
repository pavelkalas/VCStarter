cmake_minimum_required(VERSION 3.15)
project(VCStarter CXX)

# Must be built as 32-bit:  cmake -A Win32 -DDETOURS_DIR=C:/path/to/Detours ..
if(NOT CMAKE_SIZEOF_VOID_P EQUAL 4)
  message(FATAL_ERROR "VCStarter must be built for x86 (use -A Win32)")
endif()

set(DETOURS_DIR "" CACHE PATH "Microsoft Detours root (contains include/ and lib.X86/)")

add_library(VCStarter SHARED
  src/dllmain.cpp
  src/config.cpp
  src/memory.cpp
  src/d3d8to9.cpp
  src/game_hooks.cpp
  src/bullets.cpp
)

target_include_directories(VCStarter PRIVATE src ${DETOURS_DIR}/include)
target_link_directories(VCStarter PRIVATE ${DETOURS_DIR}/lib.X86)
target_compile_definitions(VCStarter PRIVATE _CRT_SECURE_NO_WARNINGS)
target_link_libraries(VCStarter PRIVATE detours d3d9 dsound dxguid imm32 user32 advapi32)

# The original was built with VS2013 (MSVCR120/MSVCP120). Static CRT avoids the dependency.
set_property(TARGET VCStarter PROPERTY MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
