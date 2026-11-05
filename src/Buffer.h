#ifndef SDR_CAPSTONE_BUFFER_H
#define SDR_CAPSTONE_BUFFER_H

#include <complex>
#include <vector>

//Circular Buffer design

class Buffer {

private:
    std::vector<std::complex<float>> buffer;

    int capacity;
    int readIndex;
    int writeIndex;
    int count;

public:

    Buffer(int capacity);

    //getters and setters
    int getCapacity();
    int getReadIndex();
    int getWriteIndex();
    int getCount();
    void setReadIndex(int index);
    void setWriteIndex(int index);
    void setCount(int count);

    //easy calls for logic
    bool isEmpty();
    bool isFull();

    //how we interact with the buffer
    void write(std::complex<float> value);
    std::complex<float> read();
    std::complex<float> get(int i);

    //Get a sample using its physical index, without recalculating modulo for each FIR tap
    const std::complex<float>& getAtIndex(int index) const;
};

#endif //SDR_CAPSTONE_BUFFER_H