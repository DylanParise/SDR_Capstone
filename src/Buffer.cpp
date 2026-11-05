#include "Buffer.h"

// constructor :: says this buffer functions belongs to the class Buffer
Buffer::Buffer(int capacity) {
    this->capacity = capacity;
    this->readIndex = 0;
    this->writeIndex = 0;
    this->count = 0;

    this->buffer.resize(capacity);
}

//getters for relevant info
int Buffer::getCapacity() {return this->capacity;}
int Buffer::getReadIndex() {return this->readIndex;}
int Buffer::getWriteIndex() {return this->writeIndex;}
int Buffer::getCount() {return this->count;}

//setters (we do not change capacity it is set when created)
void Buffer::setReadIndex(int index) {this->readIndex = index;}
void Buffer::setWriteIndex(int index) {this->writeIndex = index;}
void Buffer::setCount(int count) {this->count = count;}

//check if buffer is empty or full
bool Buffer::isEmpty() {return this->count == 0;}
bool Buffer::isFull() {return this->count == this->capacity;}

//write in new values like a queue % capacity for remainder when we overwrite oldest value
void Buffer::write(std::complex<float> value) {

    //If we must overwrite oldest index then you need to increment read index!
    if (isFull()) {
        this->buffer[this->writeIndex] = value;
        setReadIndex((readIndex + 1) % capacity);
    }
    else {
        this->buffer[this->writeIndex] = value;
    }

    setWriteIndex((writeIndex + 1) % capacity);
    if (this->count < capacity) {
        setCount(count+1);
    }
}

std::complex<float> Buffer::read() {

    if (isEmpty()) {return {-1, -1};}

    //temp variable so we can increment readIndex
    std::complex<float> x = this->buffer[this->readIndex];

    //increment readIndex and decrement count
    setReadIndex((readIndex + 1) % capacity);
    setCount(count-1);

    return x;
}

//Gets the newest value from the buffer. Used in the FIR filter
std::complex<float> Buffer::get(int i) {
    if (isEmpty()) {return {-1, -1};}

    //this makes the 0 input for i return the newest value
    int index = (writeIndex - 1 - i + capacity) % capacity;

    return this->buffer[index];
}

//Direct access is used after the FIR filter calculates the initial index
const std::complex<float>& Buffer::getAtIndex(int index) const {
    return this->buffer[index];
}