#include <iostream>
#include <cassert>
#include "../Tuner.h"

int main() {

    Tuner tuner(100000000, 100200000, 1000000);

    assert(tuner.getCenterFrequency() == 100000000);
    assert(tuner.getTunedFrequency() == 100200000);
    assert(tuner.getSampleRate() == 1000000);
    assert(tuner.getPhase() == 0.0);
    assert(tuner.getFrequencyOffset() == 200000);

    std::cout << "Tuner test passed!" << std::endl;

    return 0;
}