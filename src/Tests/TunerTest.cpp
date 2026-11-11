// Keep assert() active even in Release builds, where CMake defines NDEBUG.
#undef NDEBUG
#include <iostream>
#include <cassert>
#include <cmath>
#include <complex>
#include "../Tuner.h"
#include "../MathConstants.h"

using sdr::PI;

int main() {

    // Test tuning a 200 kHz signal down to 0 Hz
    Tuner tuneTest(100000000, 100200000, 1000000);

    float signalFrequency = 200000;
    float sampleRate = 1000000;

    for (int n = 0; n < 10; n++) {

        float signalPhase = (2.0 * PI * signalFrequency * n) / sampleRate;

        std::complex<float> inputSample(
            cos(signalPhase),
            sin(signalPhase)
        );

        std::complex<float> outputSample = tuneTest.tune(inputSample);

        assert(std::abs(outputSample.real() - 1.0) < 0.0001);
        assert(std::abs(outputSample.imag() - 0.0) < 0.0001);
    }

    std::cout << "Tuning test passed!" << std::endl;

    


    // Test tuning a -200 kHz signal up to 0 Hz
    Tuner negativeTuneTest(100000000, 99800000, 1000000);

    float negativeSignalFrequency = -200000;
    float negativeSampleRate = 1000000;

    for (int n = 0; n < 10; n++) {

        float signalPhase =
            (2.0 * PI * negativeSignalFrequency * n)
            / negativeSampleRate;

        std::complex<float> inputSample(
            cos(signalPhase),
            sin(signalPhase)
        );

        std::complex<float> outputSample =
            negativeTuneTest.tune(inputSample);

        assert(std::abs(outputSample.real() - 1.0) < 0.0001);
        assert(std::abs(outputSample.imag() - 0.0) < 0.0001);
    }

    std::cout << "Negative tuning test passed!" << std::endl;




    // Test changing the tuned frequency
    Tuner setterTest(100000000, 100200000, 1000000);

    setterTest.setTunedFrequency(100300000);

    // Check new tuned frequency
    assert(setterTest.getTunedFrequency() == 100300000);

    // Check new frequency offset
    assert(setterTest.getFrequencyOffset() == 300000);

    // Check new phase increment
    float expectedNewPhaseIncrement =
        (2.0 * PI * 300000) / 1000000;

    assert(std::abs(
        setterTest.getPhaseIncrement() - expectedNewPhaseIncrement
    ) < 0.0001);

    std::cout << "Tuned frequency setter test passed!" << std::endl;

    return 0;
}