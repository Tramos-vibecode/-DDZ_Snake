cmake_minimum_required(VERSION 3.16)
project(SnakeOverdrive LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# The bundled SFML binaries are built for Windows x64 with MSVC.
if(NOT WIN32 OR NOT MSVC OR NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
    message(FATAL_ERROR "Build with MSVC for Windows x64 (use -A x64 in Visual Studio).")
endif()

# The bundled SFML 2.6.2 config fills OpenAL but links OpenAL::OpenAL.
add_library(OpenAL INTERFACE)
add_library(OpenAL::OpenAL ALIAS OpenAL)
set(SFML_STATIC_LIBRARIES ON)
find_package(SFML 2.6 CONFIG REQUIRED COMPONENTS graphics audio
    PATHS "${CMAKE_CURRENT_SOURCE_DIR}/SFML"
    NO_DEFAULT_PATH
)

add_executable(snake_full_game WIN32 src/main_full_game.cpp)
set_target_properties(snake_full_game PROPERTIES OUTPUT_NAME "Snake-Overdrive")
target_link_libraries(snake_full_game PRIVATE sfml-main sfml-audio)
add_custom_command(TARGET snake_full_game POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_CURRENT_SOURCE_DIR}/SFML/bin/openal32.dll"
        "$<TARGET_FILE_DIR:snake_full_game>"
    VERBATIM
)

# The three prototypes each have their own main and remain separately runnable.
add_executable(snake_ui src/snake_ui_member1.cpp)
add_executable(snake_player src/snake_player_member2.cpp)
add_executable(snake_world src/snake_world_member3.cpp)

foreach(target IN ITEMS snake_full_game snake_ui snake_player snake_world)
    target_compile_options(${target} PRIVATE /utf-8)
    target_link_libraries(${target} PRIVATE sfml-graphics)
endforeach()
