
#include "StereoDecoder.h"
#include "TapGenerator.h"
#include "MathConstants.h"

#include <algorithm>
#include <cmath>
#include <vector>

namespace {

constexpr float PI = sdr::PI_F;

// Generate band-pass taps for the 19 kHz pilot
std::vector<float> createPilotTaps(float sampleRate) {

    auto highTaps = TapGenerator::lowPass(
        401, 21000.0f, sampleRate
    );

    auto lowTaps = TapGenerator::lowPass(
        401, 17000.0f, sampleRate
    );

    // Subtract low-pass filters to create band-pass
    std::vector<float> bandPassTaps(401);

    for (int i = 0; i < 401; i++) {
        bandPassTaps[i] = highTaps[i] - lowTaps[i];
    }

    return bandPassTaps;
}

}

// Constructor
StereoDecoder::StereoDecoder(float sampleRate)
    : sumFilter(
        TapGenerator::lowPass(201, 15000.0f, sampleRate),
        1
    ),
      pilotFilter(
        createPilotTaps(sampleRate),
        1
    ),
      differenceFilter(
        TapGenerator::lowPass(201, 15000.0f, sampleRate),
        1
    ),
      pilotSample(std::nullopt),
      sampleRate(sampleRate),
      pllPhase(0.0f),
      pllFrequency(2.0f * PI * 19000.0f / sampleRate),
      pllAlpha(0.01f),
      pllBeta(0.00001f),
      pilotAmplitude(1.0f),
      pllPhaseDetectorError(0.0f),
      carrier38kSample(std::nullopt),
      alignedSumSample(std::nullopt),
      differenceSample(std::nullopt) {
}

// Update PLL using filtered 19 kHz pilot
void StereoDecoder::updatePLL(float pilot) {

    // Estimate pilot amplitude
    pilotAmplitude += 0.001f *
        ((PI / 2.0f) * std::abs(pilot) - pilotAmplitude);

    // Calculate phase detector error
    float phaseError =
        -2.0f * pilot * std::sin(pllPhase)
        / std::max(pilotAmplitude, 1.0f);

    // Limit phase corrections
    phaseError = std::clamp(
        phaseError, -1.0f, 1.0f
    );

    // Store error for diagnostics
    pllPhaseDetectorError = phaseError;

    // Correct oscillator frequency
    pllFrequency += pllBeta * phaseError;

    // Limit frequency around 19 kHz
    float minFrequency =
        2.0f * PI * 18500.0f / sampleRate;

    float maxFrequency =
        2.0f * PI * 19500.0f / sampleRate;

    pllFrequency = std::clamp(
        pllFrequency, minFrequency, maxFrequency
    );

    // Correct oscillator phase
    float correctedPhase =
        pllPhase + pllAlpha * phaseError;

    // Generate 38 kHz carrier
    // The PLL locks so that pilot = cos(phase). Broadcast FM sends the
    // pilot as sin(wt) and L-R on sin(2wt), so phase = wt - pi/2 and the
    // matching carrier is sin(2wt) = -sin(2 * phase).
    carrier38kSample = -std::sin(
        2.0f * correctedPhase
    );

    // Advance oscillator phase
    pllPhase = std::remainder(
        correctedPhase + pllFrequency,
        2.0f * PI
    );
}

// Process FM multiplex signal
std::optional<float> StereoDecoder::process(float sample) {

    // Clear previous output samples
    alignedSumSample = std::nullopt;
    differenceSample = std::nullopt;

    // Extract L+R audio
    auto sumOutput = sumFilter.process(
        {sample, 0.0f}
    );

    // Extract 19 kHz pilot
    auto pilotOutput = pilotFilter.process(
        {sample, 0.0f}
    );

    // Delay multiplex to match the pilot filter
    multiplexDelay.push_back(sample);

    std::optional<float> delayedMultiplex;

    if (multiplexDelay.size() > PILOT_DELAY) {

        delayedMultiplex = multiplexDelay.front();
        multiplexDelay.pop_front();
    }

    // Update PLL when pilot is available
    if (pilotOutput) {

        pilotSample = pilotOutput->real();

        updatePLL(*pilotSample);
    }
    else {
        pilotSample = std::nullopt;
        carrier38kSample = std::nullopt;
        pllPhaseDetectorError = 0.0f;
    }

    // Recover L-R using the 38 kHz carrier
    if (delayedMultiplex && carrier38kSample) {

        // Multiply by twice the recovered carrier
        float mixedSignal =
            2.0f * (*delayedMultiplex) *
            (*carrier38kSample);

        // Low-pass filter to extract L-R
        auto diffOutput = differenceFilter.process(
            {mixedSignal, 0.0f}
        );

        if (diffOutput) {
            differenceSample = diffOutput->real();
        }
    }

    // Delay L+R to align with the L-R output
    if (sumOutput) {

        sumDelay.push_back(sumOutput->real());

        if (sumDelay.size() > PILOT_DELAY) {

            alignedSumSample = sumDelay.front();
            sumDelay.pop_front();
        }
    }

    // Preserve existing mono output
    if (!sumOutput) {
        return std::nullopt;
    }

    return sumOutput->real();
}

// Return filtered 19 kHz pilot
std::optional<float> StereoDecoder::getPilotSample() const {
    return pilotSample;
}

// Return reconstructed 38 kHz carrier
std::optional<float> StereoDecoder::get38kCarrierSample() const {
    return carrier38kSample;
}

// Return delay-aligned L+R audio
std::optional<float> StereoDecoder::getAlignedSumSample() const {
    return alignedSumSample;
}

// Return recovered L-R audio
std::optional<float> StereoDecoder::getDifferenceSample() const {
    return differenceSample;
}

// Return PLL frequency in Hz
float StereoDecoder::getPLLFrequencyHz() const {

    return pllFrequency * sampleRate / (2.0f * PI);
}

// Return PLL phase detector error
float StereoDecoder::getPLLPhaseDetectorError() const {

    return pllPhaseDetectorError;
}
