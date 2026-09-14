#ifndef SDR_CAPSTONE_BUFFER_H
#define SDR_CAPSTONE_BUFFER_H

#include <vector>

//Circular Buffer design

class Buffer {


private:
    std::vector<int> buffer;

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


};


#endif