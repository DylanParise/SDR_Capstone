#include <iostream>
#include <complex>
#include <cmath>
#include "../Demodulator.h"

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
        phase += 2.0f * 3.14159265f * testFrequency / sampleRate;

        // Keep phase between -pi and pi
        if (phase > 3.14159265f) {
            phase -= 2.0f * 3.14159265f;
        }
    }

    float averageError = totalError / (numSamples - 1);

    std::cout << "Expected Frequency: " << testFrequency << " Hz\n";
    std::cout << "Average Error: " << averageError << " Hz\n";

    return 0;
}