// Keep assert() active even in Release builds, where CMake defines NDEBUG.
#undef NDEBUG
#include <iostream>
#include <cassert>
#include <complex>
#include "../Buffer.h"

void testNewBuffer() {
    Buffer buffer(3);

    assert(buffer.getCapacity() == 3);
    assert(buffer.getCount() == 0);
    assert(buffer.isEmpty());
    assert(!buffer.isFull());

    std::cout << "testNewBuffer passed" << std::endl;
}

void testWrite() {
    Buffer buffer(3);

    buffer.write({1.0, 2.0});

    assert(buffer.getCount() == 1);
    assert(!buffer.isEmpty());

    std::cout << "testWrite passed" << std::endl;
}

void testRead() {
    Buffer buffer(3);

    buffer.write({1.0, 2.0});
    buffer.write({3.0, 4.0});

    assert(buffer.read() == std::complex<float>(1.0, 2.0));
    assert(buffer.read() == std::complex<float>(3.0, 4.0));

    assert(buffer.isEmpty());

    std::cout << "testRead passed" << std::endl;
}

void testGet() {
    Buffer buffer(3);

    buffer.write({1.0, 0.0});
    buffer.write({2.0, 0.0});
    buffer.write({3.0, 0.0});

    assert(buffer.get(0) == std::complex<float>(3.0, 0.0));
    assert(buffer.get(1) == std::complex<float>(2.0, 0.0));
    assert(buffer.get(2) == std::complex<float>(1.0, 0.0));

    assert(buffer.getCount() == 3);

    std::cout << "testGet passed" << std::endl;
}

void testOverwrite() {
    Buffer buffer(3);

    buffer.write({1.0, 0.0});
    buffer.write({2.0, 0.0});
    buffer.write({3.0, 0.0});

    assert(buffer.isFull());

    buffer.write({4.0, 0.0});

    assert(buffer.getCount() == 3);

    assert(buffer.read() == std::complex<float>(2.0, 0.0));
    assert(buffer.read() == std::complex<float>(3.0, 0.0));
    assert(buffer.read() == std::complex<float>(4.0, 0.0));

    std::cout << "testOverwrite passed" << std::endl;
}

int main() {

    testNewBuffer();
    testWrite();
    testRead();
    testGet();
    testOverwrite();

    std::cout << "All Buffer tests passed!" << std::endl;

    return 0;
}