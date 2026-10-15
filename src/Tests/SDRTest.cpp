
#include "../Tuner.h"
#include "../TapGenerator.h"
#include "../Filter.h"
#include "../Demodulator.h"
#include "../DCBlocker.h"
#include "../Deemphasis.h"
#include "../IqWavReader.h"
#include "../AudioWavWriter.h"

#include <complex>
#include <cstdint>
#include <iostream>
#include <stdexcept>
#include <string>

namespace {

constexpr float INPUT_RATE = 4000000.0f;
constexpr float FIRST_RATE = 1000000.0f;
constexpr float IQ_RATE = 250000.0f;
constexpr uint32_t AUDIO_RATE = 50000;
constexpr float TUNE_OFFSET_HZ = -1200000.0f;
constexpr float DEEMPHASIS_US = 50.0f;
constexpr float AUDIO_GAIN = 0.85f / 75000.0f;

const std::string INPUT_FILE =
    "../bfm.2021-12-16T14_23_16_147.wav";

const std::string OUTPUT_FILE = "SDR_Audio_Neg1100kHz_3.wav";

}

int main() {
    try {
        // Open our recorded I/Q samples
        IqWavReader reader(INPUT_FILE);

        if (reader.getSampleRate() !=
            static_cast<uint32_t>(INPUT_RATE)) {
            throw std::runtime_error(
                "Expected 4 MHz I/Q recording"
            );
        }

        // Open output audio file
        AudioWavWriter writer(OUTPUT_FILE, AUDIO_RATE);

        // Initialize DSP classes
        Tuner tuner(0.0f, TUNE_OFFSET_HZ, INPUT_RATE);

        Filter iqFilter1(
            TapGenerator::lowPass(129, 190000.0f, INPUT_RATE),
            4
        );

        Filter iqFilter2(
            TapGenerator::lowPass(201, 95000.0f, FIRST_RATE),
            4
        );

        Demodulator demodulator(IQ_RATE);

        DCBlocker dcBlocker(0.0001f);
        Deemphasis deemphasis(IQ_RATE, DEEMPHASIS_US);

        Filter audioFilter(
            TapGenerator::lowPass(151, 15000.0f, IQ_RATE),
            5
        );

        // Process incoming I/Q samples
        uint64_t filteredIqSamples = 0;
        std::complex<float> iq;

        while (reader.readSample(iq)) {

            // Digital tuning
            auto tuned = tuner.tune(iq);

            // First FIR filter and decimation
            auto stage1 = iqFilter1.process(tuned);

            if (!stage1) continue;

            // Second FIR filter and decimation
            auto stage2 = iqFilter2.process(*stage1);

            if (!stage2) continue;

            filteredIqSamples++;

            // FM demodulation
            float fm = demodulator.process(*stage2);

            // Remove DC offset
            float audio = dcBlocker.process(fm);

            // Apply de-emphasis
            float filteredAudio = deemphasis.process(audio);

            // Audio FIR filter and decimation
            auto audioOut = audioFilter.process(
                {filteredAudio, 0.0f}
            );

            if (!audioOut) continue;

            // Scale and write to WAV
            writer.writeSample(
                audioOut->real() * AUDIO_GAIN
            );
        }

        // Finalize WAV header
        writer.close();

        // Print results
        std::cout << "Input I/Q samples: "
                  << reader.getSamplesRead() << '\n';

        std::cout << "Filtered I/Q samples: "
                  << filteredIqSamples << '\n';

        std::cout << "Audio samples: "
                  << writer.getSamplesWritten() << '\n';

        std::cout << "Audio duration: "
                  << static_cast<double>(
                         writer.getSamplesWritten()
                     ) / AUDIO_RATE
                  << " seconds\n";

        std::cout << "Clipped audio samples: "
                  << writer.getClippedSamples() << '\n';

        std::cout << "Output: "
                  << OUTPUT_FILE << '\n';

        return 0;

    } catch (const std::exception& e) {
        std::cerr << "SDR test failed: "
                  << e.what() << '\n';
        return 1;
    }
}
