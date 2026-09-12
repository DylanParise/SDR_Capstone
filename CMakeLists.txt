cmake_minimum_required(VERSION 3.20)

project(SDR_Capstone)

set(CMAKE_CXX_STANDARD 17)

add_executable(SDR_Capstone
        main.cpp
        Buffer.cpp
)