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
        src/filter.cpp
        src/Buffer.cpp
)
add_executable(TunerTest
        src/Tests/TunerTest.cpp
        src/Tuner.cpp
)
add_executable(SDRTest
        src/Tests/SDRTest.cpp
        src/Tuner.cpp
        src/filter.cpp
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
add_executable(DemodulatorTest.cpp
        src/Tests/DemodulatorTest.cpp
        src/Demodulator.cpp
        src/Tuner.cpp
        src/filter.cpp
        src/Buffer.cpp
        src/TapGenerator.cpp



)
add_executable(StereoDecoderTest.cpp
        src/Tests/StereoDecoderTest.cpp
        src/Tuner.cpp
        src/filter.cpp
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

add_executable(TransmissionTest.cpp
        src/Tests/TransmissionTest.cpp
        src/Tuner.cpp
        src/filter.cpp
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
)
if (WIN32)
    target_link_libraries(TransmissionTest.cpp ws2_32)
endif()