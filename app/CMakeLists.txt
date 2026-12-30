cmake_minimum_required(VERSION 3.20)
project(wuhu_vr VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# OpenXR-SDK is fetched at the pinned commit from THIRD-PARTY.md and built in the
# build tree. Pass -DFETCHCONTENT_SOURCE_DIR_OPENXR_SDK=<path> to reuse a local
# checkout without network access.
set(BUILD_LOADER ON CACHE BOOL "" FORCE)
set(BUILD_API_LAYERS OFF CACHE BOOL "" FORCE)
set(BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(BUILD_CONFORMANCE_TESTS OFF CACHE BOOL "" FORCE)
set(BUILD_SDK_TESTS OFF CACHE BOOL "" FORCE)
set(BUILD_SPECIFICATION OFF CACHE BOOL "" FORCE)
set(BUILD_FORCE_GENERATION OFF CACHE BOOL "" FORCE)
set(BUILD_WITH_SYSTEM_JSONCPP OFF CACHE BOOL "" FORCE)

if(MINGW)
    # MinGW's winapifamily.h does not define WINAPI_PARTITION_SYSTEM. The OpenXR
    # common header references it and the loader builds with -Werror=undef.
    add_compile_definitions(WINAPI_PARTITION_SYSTEM=1)
endif()

include(FetchContent)
FetchContent_Declare(openxr_sdk
    GIT_REPOSITORY https://github.com/KhronosGroup/OpenXR-SDK.git
    GIT_TAG 955db1688a7e783c24a3a6bf48f9ebef203715b9
    GIT_SHALLOW FALSE
)
FetchContent_MakeAvailable(openxr_sdk)

if(WIN32 AND NOT ANDROID)
    add_executable(wuhu_hello_vr
        src/main_win32.cpp
        src/hello_vr.cpp
        src/gfx_win32_d3d11.cpp
    )
    target_compile_definitions(wuhu_hello_vr PRIVATE
        XR_USE_PLATFORM_WIN32
        XR_USE_GRAPHICS_API_D3D11
        NOMINMAX
        WIN32_LEAN_AND_MEAN
    )
    target_link_libraries(wuhu_hello_vr PRIVATE openxr_loader d3d11)
    if(MSVC)
        target_compile_options(wuhu_hello_vr PRIVATE /W4 /permissive-)
    else()
        target_compile_options(wuhu_hello_vr PRIVATE -Wall -Wextra -Wno-missing-field-initializers)
    endif()
endif()

if(ANDROID)
    set(WUHU_APP_GLUE_DIR "${ANDROID_NDK}/sources/android/native_app_glue")
    add_library(main SHARED
        src/main_android.cpp
        src/hello_vr.cpp
        src/gfx_android_vulkan.cpp
        "${WUHU_APP_GLUE_DIR}/android_native_app_glue.c"
    )
    target_include_directories(main PRIVATE "${WUHU_APP_GLUE_DIR}")
    target_compile_definitions(main PRIVATE
        XR_USE_PLATFORM_ANDROID
        XR_USE_GRAPHICS_API_VULKAN
    )
    target_link_libraries(main PRIVATE openxr_loader android log vulkan)
    target_link_options(main PRIVATE
        "-u" "ANativeActivity_onCreate"
        "-Wl,-z,max-page-size=16384"
    )
    target_compile_options(main PRIVATE -Wall -Wextra -Wno-missing-field-initializers)
    set_target_properties(main PROPERTIES OUTPUT_NAME "main")
endif()
