// Keep assert() active even in Release builds, where CMake defines NDEBUG.
#undef NDEBUG
#include <iostream>
#include <cassert>
#include <complex>
#include <vector>
#include "../Filter.h"


void testDecimation() {

    std::vector<float> taps = {1.0};

    Filter testFilter(taps, 3);

    auto output1 = testFilter.process({1.0, 0.0});
    auto output2 = testFilter.process({2.0, 0.0});
    auto output3 = testFilter.process({3.0, 0.0});

    assert(!output1.has_value());
    assert(!output2.has_value());
    assert(output3.has_value());

    assert(output3.value() == std::complex<float>(3.0, 0.0));

    std::cout << "testDecimation passed" << std::endl;
}


void testFilterMath() {

    std::vector<float> taps = {0.5, 0.3, 0.2};

    Filter testFilter(taps, 1);

    auto output1 = testFilter.process({10.0, 0.0});
    auto output2 = testFilter.process({20.0, 0.0});
    auto output3 = testFilter.process({30.0, 0.0});

    //history isn't full yet
    assert(!output1.has_value());
    assert(!output2.has_value());

    //30 is newest, then 20, then 10
    //0.5(30) + 0.3(20) + 0.2(10) = 23
    assert(output3.has_value());
    assert(output3.value() == std::complex<float>(23.0, 0.0));

    std::cout << "testFilterMath passed" << std::endl;
}


void testComplexSamples() {

    std::vector<float> taps = {0.5, 0.5};

    Filter testFilter(taps, 1);

    auto output1 = testFilter.process({2.0, 4.0});
    auto output2 = testFilter.process({6.0, 8.0});

    //history isn't full after first sample
    assert(!output1.has_value());

    //newest sample = 6 + 8i
    //oldest sample = 2 + 4i
    //
    //0.5(6 + 8i) + 0.5(2 + 4i)
    //= (3 + 4i) + (1 + 2i)
    //= 4 + 6i

    assert(output2.has_value());
    assert(output2.value() == std::complex<float>(4.0, 6.0));

    std::cout << "testComplexSamples passed" << std::endl;
}


int main() {

    testDecimation();
    testFilterMath();
    testComplexSamples();

    std::cout << "All Filter tests passed!" << std::endl;

    return 0;
}