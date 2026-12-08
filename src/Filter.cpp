//
// Created by dylan on 9/15/2026.
//

/*#include "Filter.h"

Filter::Filter(std::vector<float> taps, int decimationFactor)
    : taps(taps),
      history(taps.size()), //Must match taps length
      decimationFactor(decimationFactor),
      decimationCounter(0) {

}

int Filter::getDecimationFactor() {return this->decimationFactor;}

void Filter::setDecimationFactor(int decimationFactor) {
    this->decimationFactor = decimationFactor;
}

int Filter::getDecimationCounter() {return this->decimationCounter;}

void Filter::setDecimationCounter(int decimationCounter) {
    this->decimationCounter = decimationCounter;
}

std::optional<std::complex<float>> Filter::process(std::complex<float> sample) {

    //add sample to history
    history.write(sample);

    //wait until there are enough samples to filter
    if (!history.isFull()) {
        return std::nullopt;
    }

    //increment counter once we have enough samples
    decimationCounter++;

    //Check if it is time to return data if it isn't then return nothing
    if (decimationCounter < decimationFactor) {
        return std::nullopt;
    }

    //It is time to return data if we reach here so reset decimationCounter for future
    decimationCounter = 0;

    float sumI = 0.0f;
    float sumQ = 0.0f;

    //Start with the newest sample (the position before the next write)
    int index = history.getWriteIndex() - 1;

    if (index < 0) {
        index = history.getCapacity() - 1;
    }

    // summation of taps multiplied by history.
    //Walk backward through the circular buffer without using modulo for every tap
    for (size_t i = 0; i < taps.size(); i++) {
        const std::complex<float>& value = history.getAtIndex(index);
        const float tap = taps[i];

        sumI += tap * value.real();
        sumQ += tap * value.imag();

        index--;

        if (index < 0) {
            index = history.getCapacity() - 1;
        }
    }

    return std::complex<float>(sumI, sumQ);
}*/

// TESTING NEW CODE BELOW!

#include "Filter.h"
#include <stdexcept>
#include <utility>

Filter::Filter(std::vector<float> t, int decimationFactor)
    : taps(t.rbegin(), t.rend()),
      histI(2 * t.size(), 0.0f),
      histQ(2 * t.size(), 0.0f),
      N(t.size()),
      decimationFactor(decimationFactor) {
    if (N == 0 || decimationFactor < 1) throw std::invalid_argument("bad filter params");
}

int Filter::getDecimationFactor() { return decimationFactor; }
void Filter::setDecimationFactor(int d) { decimationFactor = d; }
int Filter::getDecimationCounter() { return decimationCounter; }
void Filter::setDecimationCounter(int c) { decimationCounter = c; }

std::optional<std::complex<float>> Filter::process(std::complex<float> sample) {
    // Write into both halves so the last N samples are always contiguous
    histI[pos] = histI[pos + N] = sample.real();
    histQ[pos] = histQ[pos + N] = sample.imag();
    pos = (pos + 1 == N) ? 0 : pos + 1;

    if (++decimationCounter < decimationFactor) return std::nullopt;
    decimationCounter = 0;

    // [pos, pos+N) = last N samples, oldest first; taps are reversed to match
    const float* I = histI.data() + pos;
    const float* Q = histQ.data() + pos;
    const float* h = taps.data();

    float sumI = 0.0f, sumQ = 0.0f;
    for (size_t k = 0; k < N; ++k) {   // no branches -> NEON-vectorizable

        sumI += h[k] * I[k];
        sumQ += h[k] * Q[k];
    }
    return std::complex<float>(sumI, sumQ);
}

void Filter::setTaps(std::vector<float> tapsIn) {
    this->taps = tapsIn;
}