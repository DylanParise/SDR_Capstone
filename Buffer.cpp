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