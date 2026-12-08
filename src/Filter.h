//
// Created by dylan on 9/15/2026.
//
/*
#ifndef SDR_CAPSTONE_FILTER_H
#define SDR_CAPSTONE_FILTER_H
#include <vector>
#include <complex>
#include <optional>
#include "Buffer.h"

class Filter {
private:
    std::vector<float> taps;
    Buffer history;

    int decimationFactor;
    int decimationCounter;

public:
    Filter(std::vector<float> taps, int decimationFactor);

    int getDecimationFactor();
    int getDecimationCounter();
    void setDecimationFactor(int decimationFactor);
    void setDecimationCounter(int decimationCounter);

    std::optional<std::complex<float>> process(std::complex<float> sample);
};

#endif //SDR_CAPSTONE_FILTER_H*/

// TESTING NEW CODE BELOW!

#pragma once
#include <complex>
#include <optional>
#include <vector>

class Filter {
public:
    Filter(std::vector<float> taps, int decimationFactor);

    std::optional<std::complex<float>> process(std::complex<float> sample);

    int getDecimationFactor();
    void setDecimationFactor(int decimationFactor);
    int getDecimationCounter();
    void setDecimationCounter(int decimationCounter);

    void setTaps(std::vector<float> tapsIn);

private:
    std::vector<float> taps;          // stored reversed (oldest-first)
    std::vector<float> histI, histQ;  // 2*N each: history stored twice
    size_t N;
    size_t pos = 0;
    int decimationFactor;
    int decimationCounter = 0;
};