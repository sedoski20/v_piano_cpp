#include "visualizer.h"

#include <algorithm>
#include <cmath>
#include <iostream>
#include <iomanip>

namespace {
constexpr double kMaxSampleValue = 32767.0;
constexpr char kBarChar = '|';
constexpr unsigned kMinFrequency = 80;    // Hz - covers guitar fundamentals
constexpr unsigned kMaxFrequency = 2000; // Hz - covers piano fundamentals up to C7

unsigned normalize_sample(int16_t sample, unsigned max_height) {
    double normalized = std::abs(sample) / kMaxSampleValue;
    return static_cast<unsigned>(std::round(normalized * max_height));
}

unsigned average_level(const std::vector<int16_t>& samples) {
    if (samples.empty()) {
        return 0;
    }

    double sum = 0.0;
    for (auto sample : samples) {
        sum += std::abs(sample);
    }

    double average = sum / samples.size();
    return static_cast<unsigned>(std::round((average / kMaxSampleValue) * 100.0));
}
} // namespace

TerminalVisualizer::TerminalVisualizer(std::size_t bar_count,
                                       unsigned max_height,
                                       bool clear_screen,
                                       bool frequency_domain)
    : bar_count_(bar_count),
      max_height_(max_height),
      clear_screen_(clear_screen),
      frequency_domain_(frequency_domain) {}

void TerminalVisualizer::render(const std::vector<int16_t>& samples, long latency_ms) {
    if (samples.empty() || bar_count_ == 0 || max_height_ == 0) {
        return;
    }

    if (clear_screen_) {
        std::cout << "\x1b[2J\x1b[H";
    }

    std::size_t sample_count = samples.size();
    std::size_t block_size = std::max<std::size_t>(1, sample_count / bar_count_);
    std::vector<unsigned> heights(bar_count_, 0);

    for (std::size_t bar = 0; bar < bar_count_; ++bar) {
        std::size_t start = bar * block_size;
        std::size_t end = std::min(sample_count, start + block_size);
        double sum = 0.0;

        for (std::size_t idx = start; idx < end; ++idx) {
            sum += std::abs(samples[idx]);
        }

        double average = (end > start) ? sum / (end - start) : 0.0;
        heights[bar] = static_cast<unsigned>(std::round((average / kMaxSampleValue) * max_height_));
    }

    for (unsigned row = max_height_; row > 0; --row) {
        for (std::size_t bar = 0; bar < bar_count_; ++bar) {
            std::cout << (heights[bar] >= row ? kBarChar : ' ');
        }
        std::cout << '\n';
    }

    for (std::size_t bar = 0; bar < bar_count_; ++bar) {
        std::cout << '-';
    }
    std::cout << '\n';
    std::cout << "Average level: " << average_level(samples) << "%";
    if (latency_ms >= 0) {
        std::cout << " | Latency: " << latency_ms << " ms";
    }
    std::cout << '\n';
}

void TerminalVisualizer::render_frequency(const std::vector<double>& magnitudes, 
                                           unsigned sample_rate,
                                           std::size_t fft_size,
                                           long latency_ms,
                                           long fft_time_us,
                                           const Note& detected_note) {
    if (magnitudes.empty() || bar_count_ == 0 || max_height_ == 0) {
        return;
    }

    if (clear_screen_) {
        std::cout << "\x1b[2J\x1b[H";
    }

    // Calculate frequency resolution
    double freq_resolution = static_cast<double>(sample_rate) / fft_size;
    
    // Find bin indices for min and max frequencies
    std::size_t min_bin = static_cast<std::size_t>(kMinFrequency / freq_resolution);
    std::size_t max_bin = static_cast<std::size_t>(kMaxFrequency / freq_resolution);
    
    // Clamp to valid range
    max_bin = std::min(max_bin, magnitudes.size() - 1);
    if (min_bin >= max_bin) {
        min_bin = 0;
    }

    // Extract magnitudes in frequency range
    std::vector<double> freq_magnitudes(magnitudes.begin() + min_bin, 
                                        magnitudes.begin() + max_bin + 1);
    
    std::size_t bin_count = freq_magnitudes.size();
    std::size_t block_size = std::max<std::size_t>(1, bin_count / bar_count_);
    std::vector<unsigned> heights(bar_count_, 0);

    // Find max magnitude for normalization
    double max_mag = 0.0;
    for (auto mag : freq_magnitudes) {
        max_mag = std::max(max_mag, mag);
    }
    if (max_mag == 0.0) max_mag = 1.0;

    for (std::size_t bar = 0; bar < bar_count_; ++bar) {
        std::size_t start = bar * block_size;
        std::size_t end = std::min(bin_count, start + block_size);
        double sum = 0.0;

        for (std::size_t idx = start; idx < end; ++idx) {
            sum += freq_magnitudes[idx];
        }

        double average = (end > start) ? sum / (end - start) : 0.0;
        heights[bar] = static_cast<unsigned>(std::round((average / max_mag) * max_height_));
    }

    for (unsigned row = max_height_; row > 0; --row) {
        for (std::size_t bar = 0; bar < bar_count_; ++bar) {
            std::cout << (heights[bar] >= row ? kBarChar : ' ');
        }
        std::cout << '\n';
    }

    for (std::size_t bar = 0; bar < bar_count_; ++bar) {
        std::cout << '-';
    }
    std::cout << '\n';
    
    // Print frequency labels
    std::cout << kMinFrequency << " Hz";
    int freq_label_spacing = bar_count_ - 8; // Approximate spacing
    if (freq_label_spacing > 0) {
        for (int i = 0; i < freq_label_spacing; ++i) {
            std::cout << ' ';
        }
    }
    std::cout << kMaxFrequency << " Hz\n";
    
    std::cout << "Frequency domain";
    if (latency_ms >= 0) {
        std::cout << " | Latency: " << latency_ms << " ms";
    }
    if (fft_time_us >= 0) {
        std::cout << " | FFT time: " << fft_time_us << " us";
    }
    if (!detected_note.name.empty()) {
        std::cout << " | Note: " << detected_note.name << " (" << std::fixed << std::setprecision(1) << detected_note.frequency << " Hz)";
    }
    std::cout << '\n';
}
