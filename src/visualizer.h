#pragma once

#include <cstdint>
#include <vector>

#include "note_detector.h"

class IVisualizer {
public:
    virtual ~IVisualizer() = default;
    virtual void render(const std::vector<int16_t>& samples, long latency_ms = -1) = 0;
};

class TerminalVisualizer : public IVisualizer {
public:
    TerminalVisualizer(std::size_t bar_count = 32,
                       unsigned max_height = 16,
                       bool clear_screen = true,
                       bool frequency_domain = false);

    void render(const std::vector<int16_t>& samples, long latency_ms = -1) override;
    void render_frequency(const std::vector<double>& magnitudes, 
                         unsigned sample_rate,
                         std::size_t fft_size,
                         long latency_ms = -1, 
                         long fft_time_us = -1,
                         const Note& detected_note = Note{"", 0.0, 0});

private:
    std::size_t bar_count_;
    unsigned max_height_;
    bool clear_screen_;
    bool frequency_domain_;
};
