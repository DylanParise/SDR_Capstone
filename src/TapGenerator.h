#ifndef SDR_CAPSTONE_TAPGENERATOR_H
#define SDR_CAPSTONE_TAPGENERATOR_H

#include <vector>

class TapGenerator {
public:
    static std::vector<float> lowPass(
        int numTaps,
        float cutoffFrequency,
        float sampleRate
    );
};

#endif