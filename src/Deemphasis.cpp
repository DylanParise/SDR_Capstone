
#include "Deemphasis.h"
#include <cmath>

Deemphasis::Deemphasis(float sampleRate, float timeConstant) {

    // Convert microseconds to seconds
    float tau = timeConstant * 0.000001f;

    // Calculate filter coefficient
    alpha = 1.0f - std::exp(-1.0f / (sampleRate * tau));

    previousOutput = 0.0f;
}

float Deemphasis::process(float sample) {

    // Apply de-emphasis filter
    previousOutput += alpha * (sample - previousOutput);

    return previousOutput;
}

void Deemphasis::reset() {
    previousOutput = 0.0f;
}
