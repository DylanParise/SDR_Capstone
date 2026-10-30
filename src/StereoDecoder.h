
#ifndef SDR_CAPSTONE_STEREODECODER_H
#define SDR_CAPSTONE_STEREODECODER_H

#include "Filter.h"

#include <deque>
#include <optional>

// Handles stereo decoding from the FM multiplex signal
class StereoDecoder {
private:
    // Extract L+R audio
    Filter sumFilter;

    // Isolate the 19 kHz stereo pilot
    Filter pilotFilter;

    // Extract L-R audio after mixing
    Filter differenceFilter;

    // Store the filtered pilot sample
    std::optional<float> pilotSample;

    // PLL variables
    float sampleRate;
    float pllPhase;
    float pllFrequency;

    // PLL correction gains
    float pllAlpha;
    float pllBeta;

    // Estimate pilot amplitude
    float pilotAmplitude;

    // PLL diagnostics
    float pllPhaseDetectorError;

    // Reconstructed 38 kHz carrier
    std::optional<float> carrier38kSample;

    // Pilot filter delay: (401 - 1) / 2
    static constexpr int PILOT_DELAY = 200;

    // Delay multiplex samples to match the pilot
    std::deque<float> multiplexDelay;

    // Delay L+R to align with L-R
    std::deque<float> sumDelay;

    // Recovered audio signals
    std::optional<float> alignedSumSample;
    std::optional<float> differenceSample;

    // Update PLL using the filtered pilot
    void updatePLL(float pilot);

public:
    StereoDecoder(float sampleRate);

    // Process incoming FM multiplex samples
    std::optional<float> process(float sample);

    // Get the filtered 19 kHz pilot
    std::optional<float> getPilotSample() const;

    // Get the reconstructed 38 kHz carrier
    std::optional<float> get38kCarrierSample() const;

    // Get the recovered L+R signal, delay aligned
    std::optional<float> getAlignedSumSample() const;

    // Get the recovered L-R signal
    std::optional<float> getDifferenceSample() const;

    // PLL diagnostics
    float getPLLFrequencyHz() const;
    float getPLLPhaseDetectorError() const;
};

#endif // SDR_CAPSTONE_STEREODECODER_H
