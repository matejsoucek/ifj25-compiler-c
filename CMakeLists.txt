cmake_minimum_required(VERSION 4.0)
project(IFJ25_compiler C)

set(CMAKE_C_STANDARD 23)
SET(CMAKE_C_FLAGS "-std=c23 -Wall -Wextra -Werror -g")

add_executable(IFJ25_compiler src/main.c)
