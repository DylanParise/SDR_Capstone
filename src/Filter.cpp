//
// Created by dylan on 9/15/2026.
//

#include "Filter.h"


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

    std::complex<float> output = {0.0f, 0.0f};

    // summation of taps multiplied by history.
    for (int i = 0; i < taps.size(); i++) {
        output += taps[i] * history.get(i);
    }

    return output;
}