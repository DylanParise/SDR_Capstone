
#include "DCBlocker.h"

DCBlocker::DCBlocker(float alpha) {
    this->alpha = alpha;
    this->dcEstimate = 0.0f;
}

float DCBlocker::process(float sample) {

    // Update the estimated DC offset
    dcEstimate += alpha * (sample - dcEstimate);

    // Remove the estimated DC offset
    float output = sample - dcEstimate;

    return output;
}

float DCBlocker::getDcEstimate() {
    return dcEstimate;
}

void DCBlocker::reset() {
    dcEstimate = 0.0f;
}

void DCBlocker::setAlpha(float alphaIn) {
    this->alpha = alphaIn;
}

float DCBlocker::getAlpha() {
    return this->alpha;
}
