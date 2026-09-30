#include "TapGenerator.h"
#include <cmath>

std::vector<float> TapGenerator::lowPass(
    int numTaps,
    float cutoffFrequency,
    float sampleRate) {

    std::vector<float> taps(numTaps);

    int M = (numTaps - 1) / 2;

    float fc = cutoffFrequency / sampleRate;

    for (int n = 0; n < numTaps; n++) {
        //Check to see if middle sample 
        if (n == M) {
            taps[n] = 2 * fc;
        }
        else {
            taps[n] = sin(2 * M_PI * fc * (n - M))
                      / (M_PI * (n - M));
        }

        float window = 0.54 - 0.46 * cos((2 * M_PI * n) / (numTaps - 1));
        taps[n] = taps[n] * window;
    }

    float sum = 0;

    for (int n = 0; n < numTaps; n++) {
        sum += taps[n];
    }

    for (int n = 0; n < numTaps; n++) {
        taps[n] = taps[n] / sum;
    }

    return taps;
}