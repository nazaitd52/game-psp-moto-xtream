cmake_minimum_required(VERSION 3.16)
project(RiderRush PSP)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(RiderRush
    src/main.cpp
)

target_include_directories(RiderRush PRIVATE src)

create_pbp_file(
    TARGET RiderRush
    TITLE "Rider Rush"
    ICON_PATH NULL
    BACKGROUND_PATH NULL
    PREVIEW_PATH NULL
)
