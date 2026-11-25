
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
#include <filesystem>

constexpr float INPUT_RATE = 4000000.0f;
constexpr float FIRST_RATE = 1000000.0f;
constexpr float IQ_RATE = 250000.0f;
constexpr uint32_t AUDIO_RATE = 50000;

constexpr float DEEMPHASIS_US = 50.0f;
constexpr float AUDIO_GAIN = 0.1f / 75000.0f;

constexpr double PI = 3.14159265358979323846;

const std::string INPUT_FILE =
    "../bfm.wav";


// test
constexpr size_t PAIRS_PER_PACKET = 367; // how many i+q pairs in a 1468 byte eth packet. each i+q is 32 bit aka 4 byte so 1468/4
constexpr uint64_t MAX_BACKLOG = 32000; // how many samples you can be behind in sending before it just skips ahead to live (32000/4000000) = ~8ms lag until it skips ahead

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

        EthernetTransmitter iqStream(3, 1468); // iq streamer
        EthernetTransmitter audioStream(1, 1468); // audio sample packets

        /*// Digital tuner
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
        );*/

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


        // new code

        // LOAD ENTIRE FM BROADCAST DATA SET INTO A VECTOR OF I & Q SAMPLES ONCE ON STARTUP
        std::vector<int16_t> broadcastDataset;

        broadcastDataset.reserve(reader.getTotalSamples()*2); // reserve space in memory for all the iq samples. one sample is consider 1 i and 1 q thats why i mult by 2 to have enough space for each i and each q

        std::cout << "Reserved space for broadcast data set. Size: " << broadcastDataset.size() << std::endl;

        int16_t i;
        int16_t q;

        while (reader.readRawSample(i, q)) {
            broadcastDataset.push_back(i); // Add the next I sample
            broadcastDataset.push_back(q); // Add the next Q sample
        }

        std::cout << "Loaded broadcast data set. Size: " << broadcastDataset.size() << std::endl;

        // LIVE STREAM OF I/Q SAMPLES TO SEND OVER ETHERNET

        using Clock = std::chrono::steady_clock;
        const auto start = Clock::now();

        size_t   pos = 0;            // position in the dataset (in pairs)
        uint64_t pairsSent = 0;      // total pairs sent since start
        uint64_t stalls = 0;         // times we fell too far behind

        auto     lastReport = start;
        uint64_t pairsAtLastReport = 0;

        while (true) {
            // How many pairs should have been sent by now
            const double elapsed = std::chrono::duration<double>(Clock::now() - start).count();
            const uint64_t due = static_cast<uint64_t>(elapsed * INPUT_RATE);

            // If the Pi stalled (another process, SD card...), skip ahead instead of
            // blasting a huge burst that would overflow the FPGA's FIFO
            if (due > pairsSent + MAX_BACKLOG) {
                pairsSent = due - MAX_BACKLOG;
                stalls++;
            }

            // Send everything that's due
            while (pairsSent < due) {
                const size_t n = std::min(PAIRS_PER_PACKET, reader.getTotalSamples() - pos); // how many samples we need to send (if at end of samples then only send as many as we have remaining)
                iqStream.sendIQPacket(&broadcastDataset[2 * pos], n);

                pos += n;
                pairsSent += n;
                if (pos == reader.getTotalSamples()) pos = 0;   // loop back to the start of the file
            }

            // Once per second: report the actual rate
            const auto now = Clock::now();
            if (now - lastReport >= std::chrono::seconds(1)) {
                const double secs = std::chrono::duration<double>(now - lastReport).count();
                std::cout << "rate: " << (pairsSent - pairsAtLastReport) / secs
                          << " pairs/s, stalls: " << stalls << '\n';
                lastReport = now;
                pairsAtLastReport = pairsSent;
            }

            // Sleep briefly; each wake-up sends ~2000 pairs (~5-6 packets)
            std::this_thread::sleep_for(std::chrono::microseconds(500));
        }


        //std::complex<float> iq;

        /*while (reader.readSample(iq)) {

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
            ethernet.addAudioSample(leftPCM, rightPCM);
            next += period;
            if (++count % 50 == 0) std::this_thread::sleep_until(next);
        }*/

        return 0;
    } catch (const std::exception& e) {
        std::cerr << "Transmission test failed: " << e.what() << '\n';

        return 1;
    }
}
