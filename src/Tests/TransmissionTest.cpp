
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

constexpr float DEEMPHASIS_US = 50.0f;
//constexpr float AUDIO_GAIN = 2.0f / 75000.0f;
float AUDIO_GAIN = 0.1f/75000.0f;

constexpr double PI = 3.14159265358979323846;

const std::string INPUT_FILE_1 = "../bfm.wav";
const std::string INPUT_FILE_2 = "../bfm_simulated.wav";

int datasetSelect = 1;

bool sweeping = false;

// test
constexpr size_t PAIRS_PER_PACKET = 367; // how many i+q pairs in a 1468 byte eth packet. each i+q is 32 bit aka 4 byte so 1468/4
constexpr uint64_t MAX_BACKLOG = 32000; // how many samples you can be behind in sending before it just skips ahead to live (32000/4000000) = ~8ms lag until it skips ahead

std::atomic<bool> IQ_STREAMER_ENABLED = true;
std::atomic<bool> IQ_RECIEVER_ENABLED = false; // this gets turned on when iq streamer is good to go
std::atomic<bool> DEBUG = false;

constexpr double CENTER_FREQ_HZ = 98.0e6;
constexpr double ADC_RATE_HZ = 25.0e6;

int minPairs = 0;

/// AAAAAAA
///
///
///
///
///
///

// blocka
DCBlocker dcBlocker(0.0001f);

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

size_t   pos = 0;            // position in the dataset (in pairs)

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
    IqWavReader reader1(INPUT_FILE_1);
    IqWavReader reader2(INPUT_FILE_2);

    /*if (reader.getSampleRate() != static_cast<uint32_t>(INPUT_RATE)) {
        throw std::runtime_error(
            "Expected 4 MHz I/Q recording"
        );
    }*/

    EthernetTransmitter iqStream(0x03, 1468); // iq streamer initialized

    // LOAD ENTIRE FM BROADCAST DATA SET INTO A VECTOR OF I & Q SAMPLES ONCE ON STARTUP
    std::vector<int16_t> broadcastDataset1;
    broadcastDataset1.reserve(reader1.getTotalSamples()*2); // reserve space in memory for all the iq samples

    std::cout << "Reserved space for broadcast data set 1. Size: " << reader1.getTotalSamples()*2 << std::endl;

    int16_t i;
    int16_t q;

    // READ THE DATA SET SAMPLES
    while (reader1.readRawSample(i, q)) {
        broadcastDataset1.push_back(i); // Add the next I sample
        broadcastDataset1.push_back(q); // Add the next Q sample
    }

    std::cout << "Loaded broadcast data set 1. Size: " << broadcastDataset1.size() << std::endl;

    std::vector<int16_t> broadcastDataset2;
    broadcastDataset2.reserve(reader2.getTotalSamples()*2); // reserve space in memory for all the iq samples

    std::cout << "Reserved space for broadcast data set 2. Size: " << reader2.getTotalSamples()*2 << std::endl;

    while (reader2.readRawSample(i, q)) {
        broadcastDataset2.push_back(i); // Add the next I sample
        broadcastDataset2.push_back(q); // Add the next Q sample
    }

    std::cout << "Loaded broadcast data set 2. Size: " << broadcastDataset2.size() << std::endl;

    std::cout << "Receiver enabled" << std::endl;
    IQ_RECIEVER_ENABLED = true;

    uint64_t dataset1 = reader1.getTotalSamples();
    uint64_t dataset2 = reader2.getTotalSamples();
    if (dataset1 < dataset2) {
        minPairs = dataset1;
    } else {
        minPairs = dataset2;
    }

    // LIVE STREAM OF I/Q SAMPLES TO SEND OVER ETHERNET

    using Clock = std::chrono::steady_clock;
    const auto start = Clock::now();

    uint64_t pairsSent = 0;      // total pairs sent since start
    uint64_t stalls = 0;         // times we fell too far behind

    auto     lastReport = start;
    uint64_t pairsAtLastReport = 0;

    while (true) {
        if (!IQ_STREAMER_ENABLED) {
            std::this_thread::sleep_for(std::chrono::milliseconds(500)); // pause for 0.5 second if streamer is off
            //std::cout << "Test1" << IQ_STREAMER_ENABLED.load() << std::endl;
            continue;
        }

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
            if (datasetSelect == 0) {
                const size_t n = std::min(PAIRS_PER_PACKET, reader1.getTotalSamples() - pos); // how many samples we need to send (if at end of samples then only send as many as we have remaining)
                iqStream.sendIQPacket(&broadcastDataset1[2 * pos], n);

                pos += n;
                pairsSent += n;
                if (pos == reader1.getTotalSamples()) pos = 0;   // loop back to the start of the file
            } else {
                const size_t n = std::min(PAIRS_PER_PACKET, reader2.getTotalSamples() - pos); // how many samples we need to send (if at end of samples then only send as many as we have remaining)
                iqStream.sendIQPacket(&broadcastDataset2[2 * pos], n);

                pos += n;
                pairsSent += n;
                if (pos == reader2.getTotalSamples()) pos = 0;   // loop back to the start of the file
            }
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
    // dc blocekr wuz here

    // Existing stereo decoder
    StereoDecoder stereoDecoder(IQ_RATE);

    // demphasis wuz here

    // filter was shere

    AudioResampler resampler;

    uint64_t count = 0;
    auto next = std::chrono::steady_clock::now();
    const auto period = std::chrono::nanoseconds(1'000'000'000LL / AUDIO_RATE);

    uint64_t filteredIqSamples = 0;
    uint64_t stereoSamples = 0;

    double sumSquares = 0.0;
    double differenceSquares = 0.0;

    std::vector<std::complex<float>> samples; // holds a packet of samples

        while (true) {

            if (!IQ_RECIEVER_ENABLED) {
                std::this_thread::sleep_for(std::chrono::milliseconds(500)); // pause for 0.5 second if receiver is off
                //std::cout << "Test1" << IQ_RECIEVER_ENABLED.load() << std::endl;
                continue;
            }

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

        if (sweeping) {
            //std::cout << "Sweep in progress. Wait until complete" << std::endl;
            continue;
        }

        if (cmd == "tune" && in) {
            // tune command and no error in syntax
            if (value >= 85.5 && value <= 110.5) {
                double tuneFreq = value * 1e6; // convert to millions of hz
                sendTuneCommand(control, tuneToPhaseInc(tuneFreq));
                std::cout << "Set tuning frequency to " << value << " MHz" << std::endl;
            } else {
                std::cout << "Invalid tune frequency <<" << std::endl;
            }
        } else if (cmd == "preset" && in && datasetSelect == 0) {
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
        } else if (cmd == "debug") {
            std::cout << "***** SDR INFORMATION *****" << std::endl;
            std::cout << "DE-EMPHASIS: " << leftDeemphasis.getTimeConstant() << " (us)" << std::endl;
            std::cout << "DC BLOCKER : " << dcBlocker.getAlpha() << " (??)" << std::endl;
            std::cout << "***************************" << std::endl;
        } else if (cmd == "stream" && in) {
            if (value > 0) {
                IQ_STREAMER_ENABLED = true;
                std::cout << "I/Q STREAMING ENABLED" << std::endl;
            } else {
                IQ_STREAMER_ENABLED = false;
                std::cout << "I/Q STREAMING DISABLED" << std::endl;
            }
        } else if (cmd == "receive" && in) {
            if (value > 0) {
                IQ_RECIEVER_ENABLED = true;
                std::cout << "I/Q RECEIVING ENABLED" << std::endl;
            } else {
                IQ_RECIEVER_ENABLED = false;
                std::cout << "I/Q RECEIVING DISABLED" << std::endl;
            }
        } else if (cmd == "dataset" && in) {
            if (value == 0) {
                datasetSelect = 0;
                std::cout << "REAL DATASET SELECTED" << std::endl;
            } else if (value == 1) {
                datasetSelect = 1;
                std::cout << "SIMULATED DATASET SELECTED" << std::endl;
            } else {
                std::cout << "Invalid dataset value" << std::endl;
            }

            if (pos >= minPairs) { // need this to prevent crashing if datasets have different size
                pos = 0;
            }
        } else if (cmd == "deemphasis" && in) {
            if (value >= 0) {
                leftDeemphasis.setTimeConstant(value);
                rightDeemphasis.setTimeConstant(value);

                std::cout << "Set de-emphasis to " << value << " microseconds" << std::endl;
            } else {
                std::cout << "Invalid de-emphasis value" << std::endl;
            }
        } else if (cmd == "dcblocker" && in) {
            if (value >= 0) {
                dcBlocker.setAlpha(value);

                std::cout << "Set dc blocker alpha to " << value << std::endl;
            } else {
                std::cout << "Invalid de-emphasis value" << std::endl;
            }
        } else if (cmd == "sweep" && in && IQ_STREAMER_ENABLED) {
            // only made this sweep command for our tests will have to fix when real hardware connect
            if (value > 0 && value <= 60) {
                std::cout << value << " second sweep is starting" << std::endl;

                double range = 4e6; // for our data sets the bandwidth is 4mhz

                double progress = 0;
                auto start = std::chrono::steady_clock::now();

                while (progress < 1) {
                    float freq = CENTER_FREQ_HZ - 2e6 + (progress * range);
                    sendTuneCommand(control, tuneToPhaseInc(freq));

                    auto now = std::chrono::steady_clock::now();

                    std::chrono::duration<double> dt = (now-start);
                    progress = dt.count()/value;

                    std::this_thread::sleep_for(std::chrono::milliseconds(1));


                }

                std::cout << "Sweep complete" << std::endl;
            } else {
                std::cout << "Invalid sweep time" << std::endl;
            }
        } else if (cmd == "lowpass" && in) {
            if (value > 0) {
                auto newTaps = TapGenerator::lowPass(151, value * 1e3, IQ_RATE);
                leftAudioFilter.setTaps(newTaps);
                rightAudioFilter.setTaps(newTaps);
                std::cout << "Set lowpass cutoff frequency to " << value << "kHz" << std::endl;
            } else {
                std::cout << "Invalid lowpass value" << std::endl;
            }
        } else if (cmd == "default") {
            auto newTaps = TapGenerator::lowPass(151, 15e3, IQ_RATE);
            leftAudioFilter.setTaps(newTaps);
            rightAudioFilter.setTaps(newTaps);

            dcBlocker.setAlpha(0.0001);

            leftDeemphasis.setTimeConstant(DEEMPHASIS_US);
            rightDeemphasis.setTimeConstant(DEEMPHASIS_US);

            std::cout << "Reset to default settings" << std::endl;
        } else {
            std::cout << "Invalid command" << std::endl;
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
