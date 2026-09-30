//
// Created by dylan on 9/15/2026.
//

#ifndef SDR_CAPSTONE_FILTER_H
#define SDR_CAPSTONE_FILTER_H
#include <vector>
#include <complex>
#include <optional>
#include "Buffer.h"


class filter {
    private:
    std::vector<float> taps;
    Buffer history;

    int decimationFactor;
    int decimationCounter;

    public:
    filter(std::vector<float> taps, int decimationFactor);

    int getDecimationFactor();
    int getDecimationCounter();
    void setDecimationFactor(int decimationFactor);
    void setDecimationCounter(int decimationCounter);

    std::optional<std::complex<float>> process(std::complex<float> sample);
    

};


#endif //SDR_CAPSTONE_FILTER_H
