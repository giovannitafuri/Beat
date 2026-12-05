cmake_minimum_required(VERSION 3.21)

project(Beat
    VERSION 0.1.0
    LANGUAGES CXX
)

option(BEAT_SANITIZE "Enable AddressSanitizer (and UBSan on GCC/Clang)" OFF)

if(MSVC)
    # Remove default CMake /EHsc so /EHs-c- does not trigger D9025 override warnings
    string(REGEX REPLACE "/EH[a-zA-Z]*" "" CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS}")
endif()

find_package(SDL3 CONFIG REQUIRED)
find_package(SDL3_image CONFIG REQUIRED)

# ---- Dear ImGui (compiled as a separate static library to isolate third-party warnings) ----
set(IMGUI_DIR "${CMAKE_CURRENT_SOURCE_DIR}/external/imgui")

add_library(imgui STATIC
    "${IMGUI_DIR}/imgui.cpp"
    "${IMGUI_DIR}/imgui_draw.cpp"
    "${IMGUI_DIR}/imgui_tables.cpp"
    "${IMGUI_DIR}/imgui_widgets.cpp"
    "${IMGUI_DIR}/backends/imgui_impl_sdl3.cpp"
    "${IMGUI_DIR}/backends/imgui_impl_sdlrenderer3.cpp"
)

target_compile_features(imgui PUBLIC cxx_std_11)
set_target_properties(imgui PROPERTIES CXX_EXTENSIONS OFF)

target_include_directories(imgui SYSTEM PUBLIC
    "${IMGUI_DIR}"
    "${IMGUI_DIR}/backends"
)

target_link_libraries(imgui PUBLIC SDL3::SDL3)

if(MSVC)
    target_compile_definitions(imgui PRIVATE _HAS_EXCEPTIONS=0 _CRT_SECURE_NO_WARNINGS)
    target_compile_options(imgui PRIVATE /EHs-c- /GR- /W0)
else()
    target_compile_options(imgui PRIVATE -fno-exceptions -fno-rtti -w)
endif()

# ---- Beat Engine ----
add_executable(beat
    src/Main.cpp
    src/Assets.cpp
    src/Atlas.cpp
    src/BatchRenderer.cpp
    src/Benchmark.cpp
    src/Camera.cpp
    src/Editor.cpp
    src/Entity.cpp
    src/Event.cpp
    src/Input.cpp
    src/Level.cpp
    src/RenderSystem.cpp
    src/Settings.cpp
    src/Systems.cpp
)

target_compile_features(beat PRIVATE cxx_std_11)
set_target_properties(beat PROPERTIES
    CXX_EXTENSIONS OFF
    VS_DEBUGGER_WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
)

target_include_directories(beat PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
)

target_include_directories(beat SYSTEM PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/external/lsmath"
)

target_link_libraries(beat PRIVATE
    imgui
    SDL3::SDL3
    SDL3_image::SDL3_image
)

target_compile_definitions(beat PRIVATE
    $<$<CONFIG:Debug>:DEBUG>
)

if(MSVC)
    target_compile_definitions(beat PRIVATE
        _HAS_EXCEPTIONS=0
        _CRT_SECURE_NO_WARNINGS
    )
    target_compile_options(beat PRIVATE
        /EHs-c-
        /GR-
        /W4
        /external:W0
        /permissive-
        /Zc:__cplusplus
    )
    if(BEAT_SANITIZE)
        # /fsanitize=address is incompatible with /RTC*, /ZI, and incremental linking in Debug
        string(REGEX REPLACE "/RTC[^ ]*" "" CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG}")
        string(REPLACE "/ZI" "/Zi" CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG}")
        target_compile_options(beat PRIVATE $<$<CONFIG:Debug>:/fsanitize=address>)
        target_link_options(beat PRIVATE $<$<CONFIG:Debug>:/INCREMENTAL:NO>)

        # Copy the ASan runtime DLL next to beat.exe in Debug builds
        get_filename_component(_compiler_bin_dir "${CMAKE_CXX_COMPILER}" DIRECTORY)
        file(GLOB _asan_dlls "${_compiler_bin_dir}/clang_rt.asan_*dynamic*.dll")
        if(_asan_dlls)
            add_custom_command(TARGET beat POST_BUILD
                COMMAND "${CMAKE_COMMAND}" -E $<IF:$<CONFIG:Debug>,copy_if_different,true>
                    ${_asan_dlls}
                    "$<TARGET_FILE_DIR:beat>"
                COMMENT "Copying AddressSanitizer runtime DLL(s) for Debug"
            )
        endif()
    endif()
else()
    target_compile_options(beat PRIVATE
        -fno-exceptions
        -fno-rtti
        -Wall
        -Wextra
        -Wpedantic
        -Wshadow
        -Wformat=2
        -Wnull-dereference
        -Wdouble-promotion
        -Wcast-align
        -Wundef
    )
    if(BEAT_SANITIZE)
        target_compile_options(beat PRIVATE
            $<$<CONFIG:Debug>:-fsanitize=address,undefined>
            $<$<CONFIG:Debug>:-fno-omit-frame-pointer>
        )
        target_link_options(beat PRIVATE
            $<$<CONFIG:Debug>:-fsanitize=address,undefined>
        )
    endif()
endif()

# Copy assets next to the built binary so it can be launched from its output directory.
add_custom_command(TARGET beat POST_BUILD
    COMMAND "${CMAKE_COMMAND}" -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/assets"
        "$<TARGET_FILE_DIR:beat>/assets"
    COMMENT "Copying assets to output directory"
)

# Copy runtime DLLs (e.g. SDL3.dll, SDL3_image.dll) next to beat.exe on Windows.
if(WIN32)
    add_custom_command(TARGET beat POST_BUILD
        COMMAND "${CMAKE_COMMAND}" -E $<IF:$<BOOL:$<TARGET_RUNTIME_DLLS:beat>>,copy_if_different,true>
            $<TARGET_RUNTIME_DLLS:beat>
            "$<TARGET_FILE_DIR:beat>"
        COMMAND_EXPAND_LISTS
    )
endif()
