// Keep assert() active even in Release builds, where CMake defines NDEBUG.
#undef NDEBUG
#include <iostream>
#include <cassert>
#include <cmath>
#include "../TapGenerator.h"


void testNumberOfTaps() {

    std::vector<float> taps = TapGenerator::lowPass(5, 1000, 10000);

    assert(taps.size() == 5);

    std::cout << "testNumberOfTaps passed" << std::endl;
}


void testTapSum() {

    std::vector<float> taps = TapGenerator::lowPass(5, 1000, 10000);

    float sum = 0;

    for (float tap : taps) {
        sum += tap;
    }

    assert(std::abs(sum - 1.0) < 0.001);

    std::cout << "testTapSum passed" << std::endl;
}


void testSymmetry() {

    std::vector<float> taps = TapGenerator::lowPass(5, 1000, 10000);

    assert(std::abs(taps[0] - taps[4]) < 0.001);
    assert(std::abs(taps[1] - taps[3]) < 0.001);

    std::cout << "testSymmetry passed" << std::endl;
}


void testDifferentNumberOfTaps() {

    std::vector<float> taps = TapGenerator::lowPass(11, 1000, 10000);

    assert(taps.size() == 11);

    std::cout << "testDifferentNumberOfTaps passed" << std::endl;
}


int main() {

    testNumberOfTaps();
    testTapSum();
    testSymmetry();
    testDifferentNumberOfTaps();

    std::cout << "All TapGenerator tests passed!" << std::endl;

    return 0;
}