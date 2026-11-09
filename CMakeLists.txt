cmake_minimum_required(VERSION 3.10)
project(citiesskylines C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

add_executable(sim main.c
        render.c
        render.h
        models.h
        lane.c
        lane.h
        simulation.c
        simulation.h)
target_compile_options(sim PRIVATE -Wall -Wextra)