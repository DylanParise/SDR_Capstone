cmake_minimum_required(VERSION 3.20)

project(SDR_Capstone LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ------------------------------------------------------------
# Core DSP library: every receiver block lives here once, and
# the app and tests link against it instead of re-listing files.
# File names must match the real case on disk, because Linux and
# macOS file systems are case-sensitive.
# ------------------------------------------------------------
add_library(sdr_core STATIC
        src/Buffer.cpp
        src/Filter.cpp
        src/TapGenerator.cpp
        src/Tuner.cpp
        src/Demodulator.cpp
        src/DCBlocker.cpp
        src/Deemphasis.cpp
        src/StereoDecoder.cpp
        src/IqWavReader.cpp
        src/AudioWavWriter.cpp
)
target_include_directories(sdr_core PUBLIC src)

# Main application
add_executable(SDR_Capstone main.cpp)
target_link_libraries(SDR_Capstone PRIVATE sdr_core)

# ------------------------------------------------------------
# Unit tests (run with: ctest --output-on-failure)
# ------------------------------------------------------------
enable_testing()

set(SDR_UNIT_TESTS
        BufferTest
        TapGeneratorTest
        FilterTest
        TunerTest
        DemodulatorTest
        StereoDecoderTest
)

foreach(test_name IN LISTS SDR_UNIT_TESTS)
    add_executable(${test_name} src/Tests/${test_name}.cpp)
    target_link_libraries(${test_name} PRIVATE sdr_core)
    add_test(NAME ${test_name} COMMAND ${test_name})
endforeach()

# End-to-end run on a recorded I/Q file. Not registered with CTest
# because it needs the large .wav recording next to the build folder.
add_executable(SDRTest src/Tests/SDRTest.cpp)
target_link_libraries(SDRTest PRIVATE sdr_core)
