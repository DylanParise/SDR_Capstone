#include <iostream>
#include "src/Buffer.h"
#include "src/demodulator.h"
#include "src/filter.h"
#include "src/tuner.h"


int main() {

    //create a buffer with a capacity of 10
    Buffer buffer(5);

    buffer.write({0, 1});
    buffer.write({2, 3});
    buffer.write({4, 5});
    buffer.write({6, 7});
    buffer.write({8, 9});
   // buffer.write({10, 11});
    //buffer.write({12, 13});

    //test that the capacity was set correctly
    std::cout << "Capacity: " << buffer.getCapacity() << std::endl;
    std::cout << "Value 1: " << buffer.read() << std::endl;
    std::cout << "Value 2: " << buffer.read() << std::endl;
    std::cout << "Value 3: " << buffer.read() << std::endl;
    std::cout << "Value 4: " << buffer.read() << std::endl;
    std::cout << "Value 5: " << buffer.read() << std::endl;

    std::cout << "Value 6: " << buffer.read() << std::endl;
    std::cout << "Value 7: " << buffer.read() << std::endl;

    return 0;
}