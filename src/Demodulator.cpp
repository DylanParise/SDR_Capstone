#include "Demodulator.h"
#include <cmath>

Demodulator::Demodulator(float sampleRate)
    : previousSample(0.0f, 0.0f),
      sampleRate(sampleRate),
      firstSample(true) {
}

float Demodulator::process(std::complex<float> sample) {

    if (firstSample) {
        previousSample = sample;
        firstSample = false;
        return 0.0f;
    }

    std::complex<float> difference = sample * std::conj(previousSample);

    float phaseDifference = std::arg(difference);

    float frequency = phaseDifference * sampleRate / (2.0f * 3.14159265f);

    previousSample = sample;

    return frequency;
}