cmake_minimum_required(VERSION 3.20)
project(tga_thumbnail LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_library(tga_thumbnail SHARED
    src/dllmain.cpp
    src/ClassFactory.cpp
    src/TgaThumbnailProvider.cpp
    src/TgaDecoder.cpp
    src/tga_thumb.def
)

set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

target_compile_definitions(tga_thumbnail PRIVATE
    WIN32_LEAN_AND_MEAN
    NOMINMAX
    UNICODE
    _UNICODE
)

target_link_libraries(tga_thumbnail PRIVATE
    ole32.lib
    shlwapi.lib
    gdi32.lib
)
