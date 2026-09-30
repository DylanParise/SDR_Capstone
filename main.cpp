#include <iostream>
#include "src/Buffer.h"
#include "src/demodulator.h"
#include "src/filter.h"
#include "src/tuner.h"
#include "src/TapGenerator.h"


int main() {
    //NEW TEST
    //This is to test the filter and taps together
    int numTaps = 51;
    float cutoffFrequency = 5000;
    float sampleRate = 48000;
    int decimationFactor = 4;

    std::vector<float> taps =
        TapGenerator::lowPass(numTaps, cutoffFrequency, sampleRate);

    filter fir(taps, decimationFactor);
}