cmake_minimum_required(VERSION 3.16)
project(SnakeChecks LANGUAGES CXX)
enable_testing()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Как и в основной сборке, используем комплект SFML из репозитория.
set(SFML_ROOT_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../SFML")
set(SFML_STATIC_LIBRARIES ON)
add_library(OpenAL INTERFACE)
add_library(OpenAL::OpenAL ALIAS OpenAL)
find_package(SFML 2.6 CONFIG REQUIRED COMPONENTS graphics audio
    PATHS "${SFML_ROOT_DIR}" NO_DEFAULT_PATH)

foreach(name IN ITEMS tail food volume)
    add_executable(check_${name} ${name}.cpp)
    target_compile_options(check_${name} PRIVATE /utf-8)
    target_link_libraries(check_${name} PRIVATE sfml-graphics sfml-audio)
    set_target_properties(check_${name} PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/${name}")
    add_custom_command(TARGET check_${name} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${SFML_ROOT_DIR}/bin/openal32.dll" "$<TARGET_FILE_DIR:check_${name}>"
        VERBATIM)
    add_test(NAME ${name} COMMAND check_${name})
endforeach()
