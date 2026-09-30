cmake_minimum_required(VERSION 3.20)

project(SDR_Capstone)

set(CMAKE_CXX_STANDARD 17)

add_executable(SDR_Capstone
        main.cpp
        src/Buffer.cpp
        src/filter.cpp
        src/filter.h
        src/demodulator.cpp
        src/demodulator.h
        src/tuner.cpp
        src/tuner.h
        src/TapGenerator.cpp
        src/TapGenerator.h
)