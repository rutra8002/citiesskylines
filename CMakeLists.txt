cmake_minimum_required(VERSION 3.10)
project(citiesskylines C)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)

add_executable(sim main.c
        render.c
        render.h
        models.h
        lane.c
        lane.h
        simulation.c
        simulation.h
        scenario.h
        scenario.c
        models.c)
target_compile_options(sim PRIVATE -Wall -Wextra)

configure_file(
        ${CMAKE_CURRENT_SOURCE_DIR}/scenario.txt
        ${CMAKE_CURRENT_BINARY_DIR}/scenario.txt
        COPYONLY
)