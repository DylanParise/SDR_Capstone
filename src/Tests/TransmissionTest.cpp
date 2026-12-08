
#include "../Tuner.h"
#include "../TapGenerator.h"
#include "../Filter.h"
#include "../Demodulator.h"
#include "../DCBlocker.h"
#include "../Deemphasis.h"
#include "../StereoDecoder.h"
#include "../IqWavReader.h"
#include "../EthernetTransmitter.h"
#include "../EthernetReceiver.h"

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
#include <atomic>
#include <sstream>

constexpr float INPUT_RATE = 4000000.0f;
constexpr float FIRST_RATE = 1000000.0f;
constexpr float IQ_RATE = 250000.0f;
constexpr uint32_t AUDIO_RATE = 50000;

constexpr float DEEMPHASIS_US = 75.0f;
//constexpr float AUDIO_GAIN = 2.0f / 75000.0f;
float AUDIO_GAIN = 1.0f/75000.0f;

constexpr double PI = 3.14159265358979323846;

const std::string INPUT_FILE = "../bfm.wav";


// test
constexpr size_t PAIRS_PER_PACKET = 367; // how many i+q pairs in a 1468 byte eth packet. each i+q is 32 bit aka 4 byte so 1468/4
constexpr uint64_t MAX_BACKLOG = 32000; // how many samples you can be behind in sending before it just skips ahead to live (32000/4000000) = ~8ms lag until it skips ahead

std::atomic<bool> IQ_STREAMER_ENABLED = true;
std::atomic<bool> IQ_RECIEVER_ENABLED = true;
std::atomic<bool> DEBUG = false;

constexpr double CENTER_FREQ_HZ = 98.0e6;
constexpr double ADC_RATE_HZ = 25.0e6;

uint32_t tuneToPhaseInc(double tuneFreq) {
    const int64_t inc = std::llround(((tuneFreq - CENTER_FREQ_HZ) / ADC_RATE_HZ) * 4294967296.0);
    return static_cast<uint32_t>(inc);   // negative offsets wrap to twos complement
}

void sendTuneCommand(EthernetTransmitter& control, uint32_t phaseInc) {
    control.addPacketData(0x01); // control
    control.addPacketData(static_cast<uint8_t>(phaseInc & 0xFF));
    control.addPacketData(static_cast<uint8_t>((phaseInc >> 8) & 0xFF));
    control.addPacketData(static_cast<uint8_t>((phaseInc >> 16) & 0xFF));
    control.addPacketData(static_cast<uint8_t>((phaseInc >> 24) & 0xFF));
    control.sendPacket();
}

void iqStreamer() { // livestream iq data!

    // SETUP THE BROADCAST WAV READER
    IqWavReader reader(INPUT_FILE);

    if (reader.getSampleRate() != static_cast<uint32_t>(INPUT_RATE)) {
        throw std::runtime_error(
            "Expected 4 MHz I/Q recording"
        );
    }

    EthernetTransmitter iqStream(0x03, 1468); // iq streamer initialized

    // LOAD ENTIRE FM BROADCAST DATA SET INTO A VECTOR OF I & Q SAMPLES ONCE ON STARTUP
    std::vector<int16_t> broadcastDataset;

    broadcastDataset.reserve(reader.getTotalSamples()*2); // reserve space in memory for all the iq samples

    std::cout << "Reserved space for broadcast data set. Size: " << reader.getTotalSamples()*2 << std::endl;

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

    while (IQ_STREAMER_ENABLED) {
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
        if (now - lastReport >= std::chrono::seconds(1) && DEBUG) {
             const double secs = std::chrono::duration<double>(now - lastReport).count();
            std::cout << "STREAMER OUTPUT: " << (pairsSent - pairsAtLastReport) / secs << " pairs/s, stalls: " << stalls << '\n';
            lastReport = now;
            pairsAtLastReport = pairsSent;
        }

        // Sleep briefly; each wake-up sends ~2000 pairs (~5-6 packets)
        std::this_thread::sleep_for(std::chrono::microseconds(500));
    }
}

// after all the processing we are at 50k samples/second. we want to resample to 48k/s to fit the audio hardware sample rate
class AudioResampler {
    double step = 50000.0 / 48000.0;   // input samples per output sample
    double pos = 0.0;                  // position between prev (0) and current (1)
    float prevL = 0.0f, prevR = 0.0f;
    bool havePrev = false;

public:
    // Feed one 50 kHz sample; calls out(l, r) for each 48 kHz sample produced
    template <typename F>
    void push(float l, float r, F&& out) {
        if (!havePrev) { prevL = l; prevR = r; havePrev = true; return; }

        while (pos < 1.0) {
            float f = static_cast<float>(pos);
            out(prevL + (l - prevL) * f, prevR + (r - prevR) * f);
            pos += step;
        }
        pos -= 1.0;
        prevL = l;
        prevR = r;
    }
};

void iqReciever() { // recieve half-processed iq samples from fpga, finish processing, then send audio data back to fpga

    EthernetReceiver iqRx(0x04, 5000);
    EthernetTransmitter audioStream(0x01, 1468); // audio sample packets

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

    AudioResampler resampler;

    uint64_t count = 0;
    auto next = std::chrono::steady_clock::now();
    const auto period = std::chrono::nanoseconds(1'000'000'000LL / AUDIO_RATE);

    uint64_t filteredIqSamples = 0;
    uint64_t stereoSamples = 0;

    double sumSquares = 0.0;
    double differenceSquares = 0.0;

    std::vector<std::complex<float>> samples; // holds a packet of samples

        while (IQ_RECIEVER_ENABLED) {

            samples.clear(); // clear old recieved samples

            if (iqRx.receiveIQPacket(samples) == 0) continue; // if we dont have a new packet then dont do anything else

            for (const auto& sample : samples) { // process all samples in packet

                // FM demodulation
                float fm = demodulator.process(sample);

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

                static auto tLast = std::chrono::steady_clock::now();
                static uint64_t cLast = 0;
                if (count % AUDIO_RATE == 0 && count > 0 && DEBUG) {

                    auto now = std::chrono::steady_clock::now();
                    double secs = std::chrono::duration<double>(now - tLast).count();
                    std::cout << "RECIEVER OUTPUT: " << (count - cLast) / secs << " samples/s" << std::endl;
                    tLast = now; cLast = count;
                }

                // add resampled L and R to ethernet buffer
                resampler.push(leftPCM, rightPCM, [&](float l, float r) {
                    audioStream.addAudioSample(l,r);
                });
                next += period;
                count ++;
            }
        }
}

void controls() {
    // MAKE CONTROL COMMAND ETHERNET CONNECTION
    EthernetTransmitter control(0x02, 1468);

    // READ COMMANDS
    std::string line;
    while (std::getline(std::cin, line)) { // get the text in terminal line on enter
        std::istringstream in(line);
        std::string cmd;

        double value = 0.0;

        in >> cmd >> value; // seperate the sent command into parts

        if (cmd == "tune" && in) {
            // tune command and no error in syntax
            if (value >= 85.5 && value <= 110.5) {
                double tuneFreq = value * 1e6; // convert to millions of hz
                sendTuneCommand(control, tuneToPhaseInc(tuneFreq));
                std::cout << "Set tuning frequency to " << value << " MHz" << std::endl;
            } else {
                std::cout << "Invalid tune frequency <<" << std::endl;
            }
        } else if (cmd == "preset" && in) {
            if (value == 0) { // no offset
                sendTuneCommand(control, tuneToPhaseInc(CENTER_FREQ_HZ));
                std::cout << "Set tuning frequency to " << CENTER_FREQ_HZ << " MHz" << std::endl;
            } else if (value == 1) { // talkshow station in dataset
                sendTuneCommand(control, tuneToPhaseInc(96.3e6));
                std::cout << "Set tuning frequency to " << 96.3 << " MHz" << std::endl;
            } else if (value == 2) { // music 1
                sendTuneCommand(control, tuneToPhaseInc(96.8e6));
                std::cout << "Set tuning frequency to " << 96.3 << " MHz" << std::endl;
            } else if (value == 3) { // music 2
                sendTuneCommand(control, tuneToPhaseInc(97.5e6));
                std::cout << "Set tuning frequency to " << 97.5 << " MHz" << std::endl;
            } else if (value == 4) { // very noisy station
                sendTuneCommand(control, tuneToPhaseInc(98.3e6));
                std::cout << "Set tuning frequency to " << 98.3 << " MHz" << std::endl;
            } else if (value == 5) { // music 3
                sendTuneCommand(control, tuneToPhaseInc(99e6));
                std::cout << "Set tuning frequency to " << 99 << " MHz" << std::endl;
            } else if (value == 6) { // classical
                sendTuneCommand(control, tuneToPhaseInc(99.6e6));
                std::cout << "Set tuning frequency to " << 99.6 << " MHz" << std::endl;
            } else {
                std::cout << "Invalid preset" << std::endl;
            }
        } else if (cmd == "volume" && in) {
            if (value < 0 || value > 10) {
                std::cout << "Invalid volume value" << std::endl;
            } else {
                AUDIO_GAIN = value / 75000;
                std::cout << "Set volume to " << value << std::endl;
            }
        } else if (cmd == "debug" && in) {
            if (value >= 0) {
                DEBUG = true;
            } else {
                DEBUG = false;
            }
        }
    }
}

// ============================================================
// Main Transmission Test - NOTE: USE A RELEASE BUILD ON CLION OR ELSE IT MAY NOT WORK AS INTENDED
// ============================================================

int main() {
    try {

        // PUT THE IQ STREAMER & IQ RECIEVER & CONTROL CMDS ON DIFFERENT THREADS
        std::thread streamer(iqStreamer);
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
        std::thread reciever(iqReciever);
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
        std::thread control(controls);

        streamer.join();
        reciever.join();
        control.join();

        return 0;
    } catch (const std::exception& e) {
        std::cerr << "Transmission test failed: " << e.what() << '\n';

        return 1;
    }
}
