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

# Code signing (pass -DSIGN_THUMBPRINT=<hex> to enable)
set(SIGN_THUMBPRINT "" CACHE STRING "Certificate thumbprint for code signing")
if(SIGN_THUMBPRINT)
    find_program(SIGNTOOL_EXE signtool
        PATHS "$ENV{WindowsSdkVerBinPath}/x64"
              "C:/Program Files (x86)/Windows Kits/10/bin/${CMAKE_VS_WINDOWS_TARGET_PLATFORM_VERSION}/x64"
    )
    if(SIGNTOOL_EXE)
        add_custom_command(TARGET tga_thumbnail POST_BUILD
            COMMAND "${SIGNTOOL_EXE}" sign /sha1 ${SIGN_THUMBPRINT} /fd SHA256
                    /t http://timestamp.digicert.com "$<TARGET_FILE:tga_thumbnail>"
            COMMENT "Signing tga_thumbnail.dll"
        )
    else()
        message(WARNING "signtool.exe not found — DLL will not be signed")
    endif()
endif()
