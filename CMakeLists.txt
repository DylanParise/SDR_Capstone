cmake_minimum_required(VERSION 3.20)

project(SDR_Capstone)

set(CMAKE_CXX_STANDARD 17)

add_executable(SDR_Capstone
        main.cpp
        src/Buffer.cpp
        src/Filter.cpp
        src/Filter.h
        src/Demodulator.cpp
        src/Demodulator.h
        src/Tuner.cpp
        src/Tuner.h
        src/TapGenerator.cpp
        src/TapGenerator.h
        src/DCBlocker.cpp
        src/DCBlocker.h
        src/Deemphasis.cpp
        src/Deemphasis.h
        src/IqWavReader.cpp
        src/IqWavReader.h
        src/AudioWavWriter.cpp
        src/AudioWavWriter.h
        src/StereoDecoder.cpp
        src/StereoDecoder.h
)
add_executable(BufferTest
        src/Tests/BufferTest.cpp
        src/Buffer.cpp
)

add_executable(TapGeneratorTest
        src/Tests/TapGeneratorTest.cpp
        src/TapGenerator.cpp
)

add_executable(FilterTest
        src/Tests/FilterTest.cpp
        src/Filter.cpp
        src/Buffer.cpp
)
add_executable(TunerTest
        src/Tests/TunerTest.cpp
        src/Tuner.cpp
)
add_executable(SDRTest
        src/Tests/SDRTest.cpp
        src/Tuner.cpp
        src/Filter.cpp
        src/Buffer.cpp
        src/TapGenerator.cpp
        src/Demodulator.cpp
        src/DCBlocker.cpp
        src/DCBlocker.h
        src/Deemphasis.cpp
        src/Deemphasis.h
        src/IqWavReader.cpp
        src/IqWavReader.h
        src/AudioWavWriter.cpp
        src/AudioWavWriter.h
        src/StereoDecoder.cpp
        src/StereoDecoder.h
)
add_executable(DemodulatorTest
        src/Tests/DemodulatorTest.cpp
        src/Demodulator.cpp
        src/Tuner.cpp
        src/Filter.cpp
        src/Buffer.cpp
        src/TapGenerator.cpp



)
add_executable(StereoDecoderTest
        src/Tests/StereoDecoderTest.cpp
        src/Tuner.cpp
        src/Filter.cpp
        src/Buffer.cpp
        src/TapGenerator.cpp
        src/Demodulator.cpp
        src/DCBlocker.cpp
        src/DCBlocker.h
        src/Deemphasis.cpp
        src/Deemphasis.h
        src/IqWavReader.cpp
        src/IqWavReader.h
        src/AudioWavWriter.cpp
        src/AudioWavWriter.h
        src/StereoDecoder.cpp
        src/StereoDecoder.h
)

add_executable(TransmissionTest
        src/Tests/TransmissionTest.cpp
        src/Tuner.cpp
        src/Filter.cpp
        src/Buffer.cpp
        src/TapGenerator.cpp
        src/Demodulator.cpp
        src/DCBlocker.cpp
        src/DCBlocker.h
        src/Deemphasis.cpp
        src/Deemphasis.h
        src/IqWavReader.cpp
        src/IqWavReader.h
        src/StereoDecoder.cpp
        src/StereoDecoder.h
        src/EthernetTransmitter.cpp
        src/EthernetTransmitter.h
        src/EthernetReceiver.cpp
        src/EthernetReceiver.h
)

if (WIN32)
    target_link_libraries(TransmissionTest ws2_32)
else()
    find_package(Threads REQUIRED)
    target_link_libraries(TransmissionTest PRIVATE Threads::Threads)
endif()

if (CMAKE_SYSTEM_PROCESSOR MATCHES "aarch64|arm")
    target_compile_options(TransmissionTest PRIVATE -mcpu=cortex-a72 -ffast-math)
endif()