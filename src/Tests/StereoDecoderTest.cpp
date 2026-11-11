// Keep assert() active even in Release builds, where CMake defines NDEBUG.
#undef NDEBUG
#include <iostream>
#include <cmath>
#include <cassert>
#include <optional>
#include "../StereoDecoder.h"
#include "../MathConstants.h"

constexpr float SAMPLE_RATE = 250000.0f;
constexpr double PI = sdr::PI;

// Test a frequency through either filter
float testFrequency(float frequency, bool testPilot) {

    StereoDecoder decoder(SAMPLE_RATE);

    double sumSquares = 0.0;
    int outputCount = 0;

    for (int n = 0; n < 10000; n++) {

        float sample = std::sin(
            2.0 * PI * frequency * n / SAMPLE_RATE
        );

        auto sumOutput = decoder.process(sample);

        std::optional<float> output;

        if (testPilot) {
            output = decoder.getPilotSample();
        }
        else {
            output = sumOutput;
        }

        if (!output || n < 1200) {
            continue;
        }

        sumSquares += (*output) * (*output);
        outputCount++;
    }

    assert(outputCount > 0);

    return std::sqrt(
        2.0 * sumSquares / outputCount
    );
}

// Test original L+R filter
void testMonoAudio() {

    float amplitude = testFrequency(1000.0f, false);

    assert(amplitude > 0.9f && amplitude < 1.1f);

    std::cout << "1 kHz audio passed: "
              << amplitude << '\n';
}

// Test 19 kHz rejection from L+R
void testPilotRejection() {

    float amplitude = testFrequency(19000.0f, false);

    assert(amplitude < 0.05f);

    std::cout << "19 kHz rejected from L+R: "
              << amplitude << '\n';
}

// Test 38 kHz rejection from L+R
void testStereoRejection() {

    float amplitude = testFrequency(38000.0f, false);

    assert(amplitude < 0.05f);

    std::cout << "38 kHz rejected from L+R: "
              << amplitude << '\n';
}

// Test 19 kHz pilot extraction
void testPilotDetection() {

    float amplitude = testFrequency(19000.0f, true);

    assert(amplitude > 0.9f && amplitude < 1.1f);

    std::cout << "19 kHz pilot passed: "
              << amplitude << '\n';
}

// Test rejection of normal audio from pilot
void testAudioRejection() {

    float amplitude = testFrequency(1000.0f, true);

    assert(amplitude < 0.05f);

    std::cout << "1 kHz rejected from pilot: "
              << amplitude << '\n';
}

// Test rejection of 38 kHz from pilot
void testHighFrequencyRejection() {

    float amplitude = testFrequency(38000.0f, true);

    assert(amplitude < 0.05f);

    std::cout << "38 kHz rejected from pilot: "
              << amplitude << '\n';
}

// Test full L+R and L-R recovery
void testStereoRecovery(
    float pilotFrequency,
    double startingPhase
) {

    StereoDecoder decoder(SAMPLE_RATE);

    constexpr int NUM_SAMPLES = 60000;
    constexpr int SETTLING_SAMPLES = 20000;

    // Total expected delay:
    // 200 samples from pilot filtering
    // 100 samples from audio filtering
    constexpr int TOTAL_DELAY = 300;

    double sumError = 0.0;
    double differenceError = 0.0;
    double leftError = 0.0;
    double rightError = 0.0;

    double sumPower = 0.0;
    double differencePower = 0.0;
    double leftPower = 0.0;
    double rightPower = 0.0;

    int outputCount = 0;

    for (int n = 0; n < NUM_SAMPLES; n++) {

        double t = static_cast<double>(n) / SAMPLE_RATE;

        // Generate separate left and right signals
        double left = 0.4 * std::sin(
            2.0 * PI * 1000.0 * t
        );

        double right = 0.25 * std::sin(
            2.0 * PI * 2000.0 * t
        );

        // Generate stereo components
        double sum = left + right;
        double difference = left - right;

        // Generate 19 kHz pilot (broadcast standard: sine)
        double pilotPhase =
            2.0 * PI * pilotFrequency * t
            + startingPhase;

        double pilot = std::sin(pilotPhase);

        // Modulate L-R onto the 38 kHz subcarrier (sin at twice the pilot phase)
        double stereoSignal =
            difference * std::sin(2.0 * pilotPhase);

        // Combine into an FM multiplex signal
        float multiplex = static_cast<float>(
            sum + pilot + stereoSignal
        );

        // Process through our stereo decoder
        decoder.process(multiplex);

        auto recoveredSum =
            decoder.getAlignedSumSample();

        auto recoveredDifference =
            decoder.getDifferenceSample();

        // Allow the PLL to synchronize
        if (n < SETTLING_SAMPLES ||
            !recoveredSum || !recoveredDifference) {
            continue;
        }

        // Reconstruct left and right audio
        double recoveredLeft =
            (*recoveredSum + *recoveredDifference) / 2.0;

        double recoveredRight =
            (*recoveredSum - *recoveredDifference) / 2.0;

        // Calculate expected delayed signals
        double delayedTime =
            static_cast<double>(n - TOTAL_DELAY)
            / SAMPLE_RATE;

        double expectedLeft = 0.4 * std::sin(
            2.0 * PI * 1000.0 * delayedTime
        );

        double expectedRight = 0.25 * std::sin(
            2.0 * PI * 2000.0 * delayedTime
        );

        double expectedSum =
            expectedLeft + expectedRight;

        double expectedDifference =
            expectedLeft - expectedRight;

        // Measure squared errors
        sumError += std::pow(
            *recoveredSum - expectedSum, 2
        );

        differenceError += std::pow(
            *recoveredDifference - expectedDifference, 2
        );

        leftError += std::pow(
            recoveredLeft - expectedLeft, 2
        );

        rightError += std::pow(
            recoveredRight - expectedRight, 2
        );

        // Measure expected signal power
        sumPower += expectedSum * expectedSum;

        differencePower +=
            expectedDifference * expectedDifference;

        leftPower += expectedLeft * expectedLeft;
        rightPower += expectedRight * expectedRight;

        outputCount++;
    }

    assert(outputCount > 0);

    // Normalize errors against expected signal RMS
    double sumRMSE =
        std::sqrt(sumError / sumPower);

    double differenceRMSE =
        std::sqrt(differenceError / differencePower);

    double leftRMSE =
        std::sqrt(leftError / leftPower);

    double rightRMSE =
        std::sqrt(rightError / rightPower);

    std::cout << "\nPilot frequency: "
              << pilotFrequency << " Hz\n";

    std::cout << "Samples compared: "
              << outputCount << '\n';

    std::cout << "L+R relative RMS error: "
              << sumRMSE * 100.0 << "%\n";

    std::cout << "L-R relative RMS error: "
              << differenceRMSE * 100.0 << "%\n";

    std::cout << "Left channel RMS error: "
              << leftRMSE * 100.0 << "%\n";

    std::cout << "Right channel RMS error: "
              << rightRMSE * 100.0 << "%\n";

    // Require recovered signals to be reasonably close
    assert(sumRMSE < 0.10);
    assert(differenceRMSE < 0.15);
    assert(leftRMSE < 0.15);
    assert(rightRMSE < 0.15);

    std::cout << "Stereo recovery passed!\n";
}

int main() {

    // Existing filter tests
    testMonoAudio();
    testPilotRejection();
    testStereoRejection();

    testPilotDetection();
    testAudioRejection();
    testHighFrequencyRejection();

    // New stereo recovery tests
    std::cout << "\n--- Stereo Recovery Tests ---\n";

    testStereoRecovery(19000.0f, 0.83);
    testStereoRecovery(19003.0f, 1.13);

    std::cout << "\nAll StereoDecoder tests passed!\n";

    return 0;
}
