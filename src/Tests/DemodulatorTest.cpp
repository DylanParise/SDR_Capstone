#include <iostream>
#include <complex>
#include <cmath>
#include "../Demodulator.h"
#include "../MathConstants.h"

using sdr::PI_F;

int main() {

    float sampleRate = 250000.0f;
    float testFrequency = 25000.0f;
    int numSamples = 1000;

    Demodulator fm(sampleRate);

    float phase = 0.0f;
    float totalError = 0.0f;

    for (int i = 0; i < numSamples; i++) {

        // Generate a complex I/Q sample
        std::complex<float> sample(cos(phase), sin(phase));

        // Process the sample
        float output = fm.process(sample);

        // Skip the first sample
        if (i > 0) {
            float error = std::abs(output - testFrequency);
            totalError += error;
        }

        // Update phase for the next sample
        phase += 2.0f * PI_F * testFrequency / sampleRate;

        // Keep phase between -pi and pi
        if (phase > PI_F) {
            phase -= 2.0f * PI_F;
        }
    }

    float averageError = totalError / (numSamples - 1);

    std::cout << "Expected Frequency: " << testFrequency << " Hz\n";
    std::cout << "Average Error: " << averageError << " Hz\n";

    // Fail (non-zero exit) so CTest can catch a regression
    if (averageError > 1.0f) {
        std::cout << "Demodulator test FAILED\n";
        return 1;
    }

    std::cout << "Demodulator test passed!\n";
    return 0;
}