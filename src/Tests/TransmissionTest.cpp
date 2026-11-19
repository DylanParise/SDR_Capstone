
#include "../Tuner.h"
#include "../TapGenerator.h"
#include "../Filter.h"
#include "../Demodulator.h"
#include "../DCBlocker.h"
#include "../Deemphasis.h"
#include "../StereoDecoder.h"
#include "../IqWavReader.h"
#include "../EthernetTransmitter.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <complex>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>
#include <thread>

constexpr float INPUT_RATE = 4000000.0f;
constexpr float FIRST_RATE = 1000000.0f;
constexpr float IQ_RATE = 250000.0f;
constexpr uint32_t AUDIO_RATE = 50000;

    constexpr float TUNE_OFFSET_HZ = 1527500.0f;
constexpr float DEEMPHASIS_US = 50.0f;
constexpr float AUDIO_GAIN = 0.1f / 75000.0f;

constexpr double PI = 3.14159265358979323846;

const std::string INPUT_FILE =
    "../bfm.2021-12-16T14_23_16_147.wav";

// ============================================================
// Main Transmission Test - NOTE: USE A RELEASE BUILD ON CLION OR ELSE IT MAY NOT WORK AS INTENDED
// ============================================================

int main() {
    try {
        uint64_t count = 0;
        auto next = std::chrono::steady_clock::now();
        const auto period = std::chrono::nanoseconds(1'000'000'000LL / AUDIO_RATE);

        IqWavReader reader(INPUT_FILE);

        if (reader.getSampleRate() !=
            static_cast<uint32_t>(INPUT_RATE)) {

            throw std::runtime_error(
                "Expected 4 MHz I/Q recording"
            );
            }

        EthernetTransmitter ethernet(1, 1468);

        // Digital tuner
        Tuner tuner(
            0.0f, TUNE_OFFSET_HZ, INPUT_RATE
        );

        // I/Q filtering: 4 MHz -> 1 MHz
        Filter iqFilter1(
            TapGenerator::lowPass(
                129, 190000.0f, INPUT_RATE
            ),
            4
        );

        // I/Q filtering: 1 MHz -> 250 kHz
        Filter iqFilter2(
            TapGenerator::lowPass(
                201, 95000.0f, FIRST_RATE
            ),
            4
        );

        // FM demodulation and DC blocking
        Demodulator demodulator(IQ_RATE);
        DCBlocker dcBlocker(0.0001f);

        // Existing stereo decoder
        StereoDecoder stereoDecoder(IQ_RATE);

        // Left and right audio processing
        Deemphasis leftDeemphasis(
            IQ_RATE, DEEMPHASIS_US
        );

        Deemphasis rightDeemphasis(
            IQ_RATE, DEEMPHASIS_US
        );

        Filter leftAudioFilter(
            TapGenerator::lowPass(
                151, 15000.0f, IQ_RATE
            ),
            5
        );

        Filter rightAudioFilter(
            TapGenerator::lowPass(
                151, 15000.0f, IQ_RATE
            ),
            5
        );

        uint64_t filteredIqSamples = 0;
        uint64_t stereoSamples = 0;

        double sumSquares = 0.0;
        double differenceSquares = 0.0;

        std::complex<float> iq;

        while (reader.readSample(iq)) {

            // Digital tuning
            auto tuned = tuner.tune(iq);

            // First I/Q FIR filter and decimation
            auto stage1 = iqFilter1.process(tuned);

            if (!stage1) continue;

            // Second I/Q FIR filter and decimation
            auto stage2 = iqFilter2.process(*stage1);

            if (!stage2) continue;

            filteredIqSamples++;

            // FM demodulation
            float fm = demodulator.process(*stage2);

            // Remove DC offset
            float multiplex = dcBlocker.process(fm);

            // Stereo decoding
            stereoDecoder.process(multiplex);

            // Get recovered stereo components
            auto sumAudio =
                stereoDecoder.getAlignedSumSample();

            auto differenceAudio =
                stereoDecoder.getDifferenceSample();

            if (!sumAudio || !differenceAudio) {
                continue;
            }

            sumSquares +=
                static_cast<double>(*sumAudio) *
                (*sumAudio);

            differenceSquares +=
                static_cast<double>(*differenceAudio) *
                (*differenceAudio);

            stereoSamples++;

            // Full stereo reconstruction
            float left =
                (*sumAudio + *differenceAudio) / 2.0f;

            float right =
                (*sumAudio - *differenceAudio) / 2.0f;

            // Independent de-emphasis
            float leftFiltered =
                leftDeemphasis.process(left);

            float rightFiltered =
                rightDeemphasis.process(right);

            // Audio filtering and decimation
            auto leftOut = leftAudioFilter.process(
                {leftFiltered, 0.0f}
            );

            auto rightOut = rightAudioFilter.process(
                {rightFiltered, 0.0f}
            );

            if (!leftOut || !rightOut) {
                continue;
            }

            float leftPCM =
                leftOut->real() * AUDIO_GAIN;

            float rightPCM =
                rightOut->real() * AUDIO_GAIN;

            static auto t0 = std::chrono::steady_clock::now();
            static auto tLast = std::chrono::steady_clock::now();
            static uint64_t cLast = 0;
            if (count % AUDIO_RATE == 0 && count > 0) {
                //double secs = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
                //std::cout << "rate: " << count / secs << " samples/s\n";

                auto now = std::chrono::steady_clock::now();
                double secs = std::chrono::duration<double>(now - tLast).count();
                std::cout << "rate: " << (count - cLast) / secs << " samples/s\n";
                tLast = now; cLast = count;
            }


            // add sample to ethernet buffer
            ethernet.addSample(leftPCM, rightPCM);
            next += period;
            if (++count % 50 == 0) std::this_thread::sleep_until(next);
        }

        return 0;
    } catch (const std::exception& e) {
        std::cerr << "Transmission test failed: " << e.what() << '\n';

        return 1;
    }
}
