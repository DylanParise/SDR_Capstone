#include <iostream>
#include "src/Buffer.h"
#include "src/demodulator.h"
#include "src/filter.h"
#include "src/tuner.h"


int main() {

    //create a buffer with a capacity of 10
    Buffer buffer(5);

    buffer.write(0);
    buffer.write(1);
    buffer.write(2);
    buffer.write(3);
    buffer.write(4);
    buffer.write(5);
    buffer.write(6);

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