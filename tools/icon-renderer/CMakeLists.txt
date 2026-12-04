cmake_minimum_required(VERSION 3.16)
project(icon-renderer C)

add_executable(icon-renderer
    main.c
    projection.c
    render3d.c
    bmp.c)

target_include_directories(icon-renderer PRIVATE .)
target_link_libraries(icon-renderer m)
