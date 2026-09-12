#include <iostream>
#include "Buffer.h"

int main() {

    //create a buffer with a capacity of 10
    Buffer buffer(10);

    //test that the capacity was set correctly
    std::cout << "Capacity: " << buffer.getCapacity() << std::endl;

    return 0;
}