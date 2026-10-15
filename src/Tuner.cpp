#include "Tuner.h"
#include <cmath>


Tuner::Tuner(float centerFrequency, float tunedFrequency, float sampleRate) {
    this->centerFrequency = centerFrequency;
    this->tunedFrequency = tunedFrequency;
    this->sampleRate = sampleRate;
    this->phase = 0.0;
    this->frequencyOffset = tunedFrequency-centerFrequency;
    this->phaseIncrement = (2.0 * M_PI * frequencyOffset) / sampleRate;
}


float Tuner::getSampleRate() {return this->sampleRate;}
float Tuner::getTunedFrequency() {return this->tunedFrequency;}
float Tuner::getCenterFrequency() {return this->centerFrequency;}
float Tuner::getPhase() {return this->phase;}
float Tuner::getFrequencyOffset() {return this->frequencyOffset;}
float Tuner::getPhaseIncrement() {return this->phaseIncrement;}

void Tuner::setTunedFrequency(float tunedFrequency) {

    this->tunedFrequency = tunedFrequency;

    this->frequencyOffset =
        tunedFrequency - centerFrequency;

    this->phaseIncrement =
        (2.0 * M_PI * frequencyOffset) / sampleRate;
}

//rotating complex oscillator
std::complex<float> Tuner::getOscillator() {

    std::complex<float> oscillator(cos(phase),-sin(phase));

    phase += phaseIncrement;
    // Keep phase bounded: otherwise float loses precision over millions of samples.
    if (phase > static_cast<float>(M_PI)) phase -= static_cast<float>(2.0 * M_PI);
    else if (phase < -static_cast<float>(M_PI)) phase += static_cast<float>(2.0 * M_PI);

    return oscillator;
}


std::complex<float> Tuner::tune(std::complex<float> sample) {
    std::complex<float> oscillator = getOscillator();
    std::complex<float> tunedSample = sample * oscillator;
    return tunedSample;
}

