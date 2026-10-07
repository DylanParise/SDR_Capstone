#include <iostream>
#include <complex>
#include <cmath>
#include <vector>
#include <optional>
#include <random>

#include "../Tuner.h"
#include "../Filter.h"
#include "../TapGenerator.h"

int main() {

    float sampleRate = 1000000;

    // Frequencies relative to the hardware center frequency
    float desiredFrequency = 200000;

    // Nearby unwanted signal
    // After tuning this will be at -150 kHz
    float unwantedFrequency = 50000;

    // Create tuner
    // Hardware centered at 100 MHz
    // We want to listen to 100.2 MHz
    Tuner tuner(100000000, 100200000, sampleRate);

    // Create low-pass filter
    int numTaps = 31;
    float cutoffFrequency = 100000;

    std::vector<float> taps =
        TapGenerator::lowPass(numTaps, cutoffFrequency, sampleRate);

    // Decimate by 4
    int decimationFactor = 4;

    Filter filter(taps, decimationFactor);

    // Random noise generator
    std::default_random_engine generator(42);
    std::normal_distribution<float> noiseDistribution(0.0, 0.1);

    // Ideal signal after tuning
    std::complex<float> idealSignal(1.0, 0.0);

    float errorBeforeFilter = 0.0;
    float errorAfterFilter = 0.0;

    int beforeCount = 0;
    int afterCount = 0;

    // Generate fake IQ samples
    for (int n = 0; n < 1000; n++) {

        // Desired signal at +200 kHz
        float desiredPhase =
            (2.0 * M_PI * desiredFrequency * n) / sampleRate;

        std::complex<float> desiredSignal(
            cos(desiredPhase),
            sin(desiredPhase)
        );

        // Unwanted signal at +50 kHz
        float unwantedPhase =
            (2.0 * M_PI * unwantedFrequency * n) / sampleRate;

        std::complex<float> unwantedSignal(
            0.5 * cos(unwantedPhase),
            0.5 * sin(unwantedPhase)
        );

        // Random IQ noise
        std::complex<float> noise(
            noiseDistribution(generator),
            noiseDistribution(generator)
        );

        // Simulated incoming IQ sample
        std::complex<float> inputSample =
            desiredSignal + unwantedSignal + noise;

        // Tune desired signal from +200 kHz to 0 Hz
        // Unwanted signal moves from +50 kHz to -150 kHz
        std::complex<float> tunedSample =
            tuner.tune(inputSample);

        // Measure error before filtering
        errorBeforeFilter +=
            std::abs(tunedSample - idealSignal);

        beforeCount++;

        // FIR filter and decimation
        std::optional<std::complex<float>> filteredSample =
            filter.process(tunedSample);

        if (filteredSample.has_value()) {

            // Measure error after filtering
            errorAfterFilter +=
                std::abs(filteredSample.value() - idealSignal);

            afterCount++;
        }
    }

    // Calculate average errors
    float averageErrorBefore =
        errorBeforeFilter / beforeCount;

    float averageErrorAfter =
        errorAfterFilter / afterCount;

    // Print results
    std::cout << "Number of taps: "
              << numTaps << std::endl;

    std::cout << "Average error before filter: "
              << averageErrorBefore << std::endl;

    std::cout << "Average error after filter: "
              << averageErrorAfter << std::endl;

    std::cout << "Input samples: "
              << beforeCount << std::endl;

    std::cout << "Output samples: "
              << afterCount << std::endl;

    std::cout << "Decimation factor: "
              << decimationFactor << std::endl;

    std::cout << "New sample rate: "
              << sampleRate / decimationFactor
              << std::endl;

    return 0;
}