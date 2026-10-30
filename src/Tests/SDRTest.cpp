
#include "../Tuner.h"
#include "../TapGenerator.h"
#include "../Filter.h"
#include "../Demodulator.h"
#include "../DCBlocker.h"
#include "../Deemphasis.h"
#include "../StereoDecoder.h"
#include "../IqWavReader.h"
#include "../AudioWavWriter.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <complex>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>

namespace {

constexpr float INPUT_RATE = 4000000.0f;
constexpr float FIRST_RATE = 1000000.0f;
constexpr float IQ_RATE = 250000.0f;
constexpr uint32_t AUDIO_RATE = 50000;

    constexpr float TUNE_OFFSET_HZ = 1527500.0f;
constexpr float DEEMPHASIS_US = 50.0f;
constexpr float AUDIO_GAIN = 0.85f / 75000.0f;

constexpr double PI = 3.14159265358979323846;
constexpr int FFT_SIZE = 8192;

const std::string INPUT_FILE =
    "../bfm.2021-12-16T14_23_16_147.wav";

const std::string OUTPUT_FILE =
    "SDR_Stereo_MS2.wav";

// ============================================================
// FFT Spectrum Analyzer
// ============================================================

struct BandPower {
    double total = 0.0;
    int bins = 0;

    void add(double value) {
        total += value;
        bins++;
    }

    double average() const {
        return bins > 0 ? total / bins : 0.0;
    }
};

class MultiplexSpectrum {
private:
    std::array<std::complex<double>, FFT_SIZE> buffer{};

    int sampleCount = 0;
    int windowsAnalyzed = 0;

    double totalMono = 0.0;
    double totalPilot = 0.0;
    double totalLower = 0.0;
    double totalUpper = 0.0;
    double totalReference = 0.0;

    void fft() {
        int j = 0;

        for (int i = 1; i < FFT_SIZE; i++) {
            int bit = FFT_SIZE / 2;

            while (j & bit) {
                j ^= bit;
                bit >>= 1;
            }

            j ^= bit;

            if (i < j) {
                std::swap(buffer[i], buffer[j]);
            }
        }

        for (int length = 2;
             length <= FFT_SIZE;
             length *= 2) {

            double angle = -2.0 * PI / length;

            std::complex<double> step(
                std::cos(angle),
                std::sin(angle)
            );

            for (int i = 0; i < FFT_SIZE; i += length) {
                std::complex<double> w(1.0, 0.0);

                for (int k = 0; k < length / 2; k++) {
                    auto even = buffer[i + k];

                    auto odd =
                        buffer[i + k + length / 2] * w;

                    buffer[i + k] = even + odd;

                    buffer[i + k + length / 2] =
                        even - odd;

                    w *= step;
                }
            }
        }
    }

    void analyzeWindow() {
        for (int i = 0; i < FFT_SIZE; i++) {
            double window = 0.5 - 0.5 * std::cos(
                2.0 * PI * i / (FFT_SIZE - 1)
            );

            buffer[i] *= window;
        }

        fft();

        BandPower mono;
        BandPower pilot;
        BandPower lower;
        BandPower upper;
        BandPower reference;

        for (int k = 1; k < FFT_SIZE / 2; k++) {
            double frequency =
                static_cast<double>(k) *
                IQ_RATE / FFT_SIZE;

            double power =
                std::norm(buffer[k]) /
                (static_cast<double>(FFT_SIZE) * FFT_SIZE);

            if (frequency >= 300.0 &&
                frequency < 15000.0)
                mono.add(power);

            if (frequency >= 18000.0 &&
                frequency < 20000.0)
                pilot.add(power);

            if (frequency >= 23000.0 &&
                frequency < 38000.0)
                lower.add(power);

            if (frequency >= 38000.0 &&
                frequency < 53000.0)
                upper.add(power);

            if (frequency >= 75000.0 &&
                frequency < 85000.0)
                reference.add(power);
        }

        totalMono += mono.average();
        totalPilot += pilot.average();
        totalLower += lower.average();
        totalUpper += upper.average();
        totalReference += reference.average();

        windowsAnalyzed++;
    }

public:
    void process(float sample) {
        buffer[sampleCount++] = {sample, 0.0};

        if (sampleCount == FFT_SIZE) {
            analyzeWindow();
            sampleCount = 0;
        }
    }

    void printResults() const {
        std::cout
            << "\n--- FM Multiplex Spectrum Analysis ---\n";

        if (windowsAnalyzed == 0) {
            std::cout << "No FFT windows analyzed.\n";
            return;
        }

        double n = windowsAnalyzed;

        double mono = totalMono / n;
        double pilot = totalPilot / n;
        double stereo =
            (totalLower + totalUpper) / (2.0 * n);
        double reference = totalReference / n;

        std::cout << "FFT windows: "
                  << windowsAnalyzed << '\n';

        std::cout << "Mono band power: "
                  << mono << '\n';

        std::cout << "Pilot region power: "
                  << pilot << '\n';

        std::cout << "Stereo band power: "
                  << stereo << '\n';

        std::cout << "Reference band power: "
                  << reference << '\n';

        std::cout << "Stereo/reference level: "
                  << 10.0 * std::log10(
                      (stereo + 1e-20) /
                      (reference + 1e-20)
                  )
                  << " dB\n";
    }
};

// ============================================================
// NEW: PLL Phase Alignment Analyzer
// ============================================================

class PLLPhaseAnalyzer {
private:
    static constexpr int WINDOW_SAMPLES = 25000;

    // Ignore the first second while filters and PLL settle.
    static constexpr int WARMUP_SAMPLES = 250000;

    uint64_t samplesSeen = 0;

    int windowSamples = 0;
    int windowsAnalyzed = 0;
    int stronglyAlignedWindows = 0;

    double sumX = 0.0;
    double sumY = 0.0;

    double sumX2 = 0.0;
    double sumY2 = 0.0;

    double sumXY = 0.0;

    double correlationTotal = 0.0;
    double minCorrelation = 1.0;
    double maxCorrelation = -1.0;

    // Also accumulate overall correlation statistics.
    double globalX = 0.0;
    double globalY = 0.0;
    double globalX2 = 0.0;
    double globalY2 = 0.0;
    double globalXY = 0.0;
    uint64_t globalSamples = 0;

    static double calculateCorrelation(
        double x,
        double y,
        double x2,
        double y2,
        double xy,
        double n
    ) {
        if (n <= 0.0) return 0.0;

        double covariance = xy / n - (x / n) * (y / n);

        double varianceX =
            x2 / n - (x / n) * (x / n);

        double varianceY =
            y2 / n - (y / n) * (y / n);

        if (varianceX <= 0.0 || varianceY <= 0.0)
            return 0.0;

        double correlation = covariance /
            std::sqrt(varianceX * varianceY);

        return std::clamp(correlation, -1.0, 1.0);
    }

    void finishWindow() {
        double correlation = calculateCorrelation(
            sumX,
            sumY,
            sumX2,
            sumY2,
            sumXY,
            windowSamples
        );

        windowsAnalyzed++;
        correlationTotal += correlation;

        minCorrelation =
            std::min(minCorrelation, correlation);

        maxCorrelation =
            std::max(maxCorrelation, correlation);

        if (correlation > 0.90)
            stronglyAlignedWindows++;

        // Print a few representative windows
        if (windowsAnalyzed <= 5 ||
            windowsAnalyzed % 20 == 0) {

            std::cout
                << "PLL Window " << windowsAnalyzed
                << " | Pilot/carrier correlation: "
                << std::fixed << std::setprecision(6)
                << correlation << '\n';
        }

        // Reset window measurements
        windowSamples = 0;

        sumX = 0.0;
        sumY = 0.0;

        sumX2 = 0.0;
        sumY2 = 0.0;

        sumXY = 0.0;
    }

public:
    void process(float pilot, float carrier38k) {
        samplesSeen++;

        if (samplesSeen <= WARMUP_SAMPLES)
            return;

        // Squaring the 19 kHz pilot produces
        // a DC component and a 38 kHz component.
        //
        // Pearson correlation removes the mean,
        // effectively excluding the DC component.
        double x =
            static_cast<double>(pilot) * pilot;

        // PLL-generated 38 kHz carrier
        double y = carrier38k;

        sumX += x;
        sumY += y;

        sumX2 += x * x;
        sumY2 += y * y;

        sumXY += x * y;

        windowSamples++;

        globalX += x;
        globalY += y;

        globalX2 += x * x;
        globalY2 += y * y;

        globalXY += x * y;

        globalSamples++;

        if (windowSamples == WINDOW_SAMPLES) {
            finishWindow();
        }
    }

    void printResults() const {
        std::cout
            << "\n--- PLL Phase Alignment Analysis ---\n";

        std::cout << "Warmup excluded: 1 second\n";

        std::cout << "Window duration: 0.1 seconds\n";

        std::cout << "Windows analyzed: "
                  << windowsAnalyzed << '\n';

        if (windowsAnalyzed == 0) {
            std::cout << "Not enough samples.\n";
            return;
        }

        double overall = calculateCorrelation(
            globalX,
            globalY,
            globalX2,
            globalY2,
            globalXY,
            static_cast<double>(globalSamples)
        );

        std::cout << std::fixed
                  << std::setprecision(6);

        std::cout << "Average window correlation: "
                  << correlationTotal / windowsAnalyzed
                  << '\n';

        std::cout << "Minimum window correlation: "
                  << minCorrelation << '\n';

        std::cout << "Maximum window correlation: "
                  << maxCorrelation << '\n';

        std::cout << "Overall correlation: "
                  << overall << '\n';

        std::cout << "Windows above 0.90: "
                  << stronglyAlignedWindows << " / "
                  << windowsAnalyzed << '\n';

        std::cout
            << "\nInterpretation:\n"
            << "Near +1: PLL carrier follows the pilot.\n"
            << "Near  0: Weak or unstable alignment.\n"
            << "Near -1: Approximately opposite 38 kHz phase.\n";

        std::cout
            << "\nNote: Pilot/carrier correlation checks "
            << "PLL synchronization, not the absolute "
            << "phase of the broadcast L-R subcarrier.\n";
    }
};

// ============================================================
// Final Stereo Audio Analyzer
// ============================================================

class StereoSeparationAnalyzer {
private:
    uint64_t frames = 0;

    double sumL = 0.0;
    double sumR = 0.0;

    double sumL2 = 0.0;
    double sumR2 = 0.0;
    double sumLR = 0.0;

    double sumDifference2 = 0.0;
    double sumMid2 = 0.0;

public:
    void process(float left, float right) {
        double l = left;
        double r = right;

        double difference = l - r;
        double mid = (l + r) / 2.0;

        frames++;

        sumL += l;
        sumR += r;

        sumL2 += l * l;
        sumR2 += r * r;
        sumLR += l * r;

        sumDifference2 += difference * difference;
        sumMid2 += mid * mid;
    }

    void printResults() const {
        std::cout
            << "\n--- Final Stereo Separation Analysis ---\n";

        if (frames == 0) return;

        double n = static_cast<double>(frames);

        double leftRMS = std::sqrt(sumL2 / n);
        double rightRMS = std::sqrt(sumR2 / n);

        double differenceRMS =
            std::sqrt(sumDifference2 / n);

        double midRMS = std::sqrt(sumMid2 / n);

        double meanL = sumL / n;
        double meanR = sumR / n;

        double varianceL = sumL2 / n - meanL * meanL;
        double varianceR = sumR2 / n - meanR * meanR;

        double covariance =
            sumLR / n - meanL * meanR;

        double correlation = 0.0;

        if (varianceL > 0.0 && varianceR > 0.0) {
            correlation = covariance /
                std::sqrt(varianceL * varianceR);
        }

        double ratio = midRMS > 0.0
            ? differenceRMS / (2.0 * midRMS)
            : 0.0;

        std::cout << "Left RMS: "
                  << leftRMS << '\n';

        std::cout << "Right RMS: "
                  << rightRMS << '\n';

        std::cout << "Difference-to-sum ratio: "
                  << ratio * 100.0 << "%\n";

        std::cout << "Left/right correlation: "
                  << correlation << '\n';
    }
};

}

// ============================================================
// Main SDR Test
// ============================================================

int main() {
    try {
        IqWavReader reader(INPUT_FILE);

        if (reader.getSampleRate() !=
            static_cast<uint32_t>(INPUT_RATE)) {

            throw std::runtime_error(
                "Expected 4 MHz I/Q recording"
            );
        }

        AudioWavWriter writer(
            OUTPUT_FILE, AUDIO_RATE, 2
        );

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

        // Diagnostic analyzers
        MultiplexSpectrum spectrum;
        PLLPhaseAnalyzer pllAnalyzer;
        StereoSeparationAnalyzer separationAnalyzer;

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

            // Analyze multiplex spectrum
            spectrum.process(multiplex);

            // Stereo decoding
            stereoDecoder.process(multiplex);

            // NEW: Measure pilot/PLL synchronization
            auto pilot =
                stereoDecoder.getPilotSample();

            auto carrier38k =
                stereoDecoder.get38kCarrierSample();

            if (pilot && carrier38k) {
                pllAnalyzer.process(
                    *pilot,
                    *carrier38k
                );
            }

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

            // Measure final channel separation
            separationAnalyzer.process(
                leftPCM, rightPCM
            );

            // Write stereo WAV frame
            writer.writeStereoSample(
                leftPCM, rightPCM
            );
        }

        writer.close();

        // ====================================================
        // Results
        // ====================================================

        std::cout << "\n--- SDR Results ---\n";

        std::cout << "Input I/Q samples: "
                  << reader.getSamplesRead() << '\n';

        std::cout << "Filtered I/Q samples: "
                  << filteredIqSamples << '\n';

        std::cout << "Stereo multiplex samples: "
                  << stereoSamples << '\n';

        std::cout << "Stereo audio frames: "
                  << writer.getSamplesWritten() << '\n';

        std::cout << "Audio duration: "
                  << static_cast<double>(
                      writer.getSamplesWritten()
                  ) / AUDIO_RATE
                  << " seconds\n";

        spectrum.printResults();

        std::cout
            << "\n--- Stereo Decoder Analysis ---\n";

        if (stereoSamples > 0) {
            double sumRMS = std::sqrt(
                sumSquares / stereoSamples
            );

            double differenceRMS = std::sqrt(
                differenceSquares / stereoSamples
            );

            std::cout << "L+R RMS: "
                      << sumRMS << '\n';

            std::cout << "L-R RMS: "
                      << differenceRMS << '\n';

            if (sumRMS > 0.0) {
                std::cout << "L-R / L+R RMS ratio: "
                          << 100.0 * differenceRMS / sumRMS
                          << "%\n";
            }
        }

        // NEW: PLL phase alignment measurements
        pllAnalyzer.printResults();

        // Existing stereo channel measurements
        separationAnalyzer.printResults();

        std::cout << "\n--- Final Settings ---\n";

        std::cout << "Tuning offset: "
                  << TUNE_OFFSET_HZ << " Hz\n";

        std::cout << "Final PLL frequency: "
                  << stereoDecoder.getPLLFrequencyHz()
                  << " Hz\n";

        std::cout << "Clipped PCM samples: "
                  << writer.getClippedSamples() << '\n';

        std::cout << "Output: "
                  << OUTPUT_FILE << '\n';

        return 0;

    }
    catch (const std::exception& e) {
        std::cerr << "SDR test failed: "
                  << e.what() << '\n';

        return 1;
    }
}
