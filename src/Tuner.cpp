#include "Tuner.h"


Tuner::Tuner(float centerFrequency, float tunedFrequency, float sampleRate) {
    this->centerFrequency = centerFrequency;
    this->tunedFrequency = tunedFrequency;
    this->sampleRate = sampleRate;
    this->phase = 0.0;
    this->frequencyOffset = tunedFrequency-centerFrequency;
}


float Tuner::getSampleRate() {return this->sampleRate;}
float Tuner::getTunedFrequency() {return this->tunedFrequency;}
float Tuner::getCenterFrequency() {return this->centerFrequency;}
float Tuner::getPhase() {return this->phase;}
float Tuner::getFrequencyOffset() {return this->frequencyOffset;}
