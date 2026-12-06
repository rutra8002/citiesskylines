cmake_minimum_required(VERSION 3.10)
project(citiesskylines C)

set(CMAKE_C_STANDARD 23)
set(CMAKE_C_STANDARD_REQUIRED ON)

set(CURSES_NEED_NCURSES TRUE)
find_package(Curses REQUIRED)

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
        models.c
        save.c
        save.h
        files.c
        files.h
        ui/layout.c
        ui/layout.h
        ui/path.c
        ui/path.h
        ui/animation.c
        ui/animation.h
        ui/animation_render.c
        ui/animation_render.h)
target_include_directories(sim PRIVATE ${CURSES_INCLUDE_DIRS})
target_link_libraries(sim PRIVATE ${CURSES_LIBRARIES})
target_compile_options(sim PRIVATE -Wall -Wextra)

file(MAKE_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/scenarios ${CMAKE_CURRENT_BINARY_DIR}/saves)
configure_file(
        ${CMAKE_CURRENT_SOURCE_DIR}/scenarios/scenario.txt
        ${CMAKE_CURRENT_BINARY_DIR}/scenarios/scenario.txt
        COPYONLY
)