cmake_minimum_required(VERSION 3.16)
project(digger C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

# ---------------------------------------------------------------------------
# raylib 5.5 (vendored in third_party/raylib)
#   Desktop : OpenGL 3.3 core, GLSL 330
#   Android : OpenGL ES 3.0, GLSL ES 300 (NativeActivity + android_native_app_glue)
# ---------------------------------------------------------------------------
set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
if(ANDROID)
    set(PLATFORM "Android" CACHE STRING "raylib platform" FORCE)
    set(OPENGL_VERSION "ES 3.0" CACHE STRING "raylib GL version" FORCE)
else()
    # DIGGER_DESKTOP_GLES=ON builds the desktop binary against OpenGL ES 3.0 (GLSL ES 300),
    # i.e. the same shader dialect as Android — used to validate shaders without a phone.
    option(DIGGER_DESKTOP_GLES "Desktop build using OpenGL ES 3.0 (Android shader check)" OFF)
    set(PLATFORM "Desktop" CACHE STRING "raylib platform" FORCE)
    if(DIGGER_DESKTOP_GLES)
        set(OPENGL_VERSION "ES 3.0" CACHE STRING "raylib GL version" FORCE)
    else()
        set(OPENGL_VERSION "3.3" CACHE STRING "raylib GL version" FORCE)
    endif()
endif()
add_subdirectory(third_party/raylib EXCLUDE_FROM_ALL)

# ---------------------------------------------------------------------------
# Game sources: every .cpp under src/ (modules core, gfx, tex, models, game)
# ---------------------------------------------------------------------------
file(GLOB_RECURSE DIGGER_SOURCES CONFIGURE_DEPENDS
    ${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp)

if(ANDROID)
    add_library(digger SHARED ${DIGGER_SOURCES})
    target_compile_definitions(digger PRIVATE DIGGER_ANDROID=1 PLATFORM_ANDROID=1)
    target_include_directories(digger PRIVATE ${ANDROID_NDK}/sources/android/native_app_glue)
    # ANativeActivity_onCreate lives in android_native_app_glue (compiled into raylib):
    # force the linker to keep it so the NativeActivity can find the entry point.
    target_link_options(digger PRIVATE "-u" "ANativeActivity_onCreate")
    target_link_libraries(digger PRIVATE raylib android log EGL GLESv3 GLESv2 OpenSLES m dl atomic)
else()
    add_executable(digger ${DIGGER_SOURCES})
    target_compile_definitions(digger PRIVATE DIGGER_DESKTOP=1)
    find_package(Threads REQUIRED)
    target_link_libraries(digger PRIVATE raylib Threads::Threads m dl)
    if(DIGGER_DESKTOP_GLES)
        target_compile_definitions(digger PRIVATE DIGGER_GLES=1)
        target_link_libraries(digger PRIVATE GLESv2)
    endif()
    # Copy assets next to the binary so `build/digger` works from any CWD.
    add_custom_command(TARGET digger POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
                ${CMAKE_CURRENT_SOURCE_DIR}/assets $<TARGET_FILE_DIR:digger>/assets)
endif()

target_include_directories(digger PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(digger PRIVATE -Wall -Wno-missing-field-initializers -Wno-unused-parameter)
endif()
