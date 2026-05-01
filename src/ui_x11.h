#pragma once

#include <X11/Xlib.h>
#include <X11/keysym.h>
#include <string>
#include <vector>
#include <cstdint>

#include "note_detector.h"

struct UIDisplayState {
    unsigned width = 1000;
    unsigned height = 720;
    std::vector<std::string> devices;
    int selected_device_index = 0;
    int active_device_index = -1;
    bool frequency_mode = true;
    std::string status_message;
    Note detected_note;
    long latency_ms = -1;
    long fft_time_us = -1;
    std::vector<int16_t> waveform;
    std::vector<double> magnitudes;
};

enum class UICommand {
    NoAction,
    Quit,
    RefreshDevices,
    OpenSelectedDevice,
    SelectPreviousDevice,
    SelectNextDevice,
    SwitchToTimeMode,
    SwitchToFrequencyMode,
    Redraw
};

class X11UI {
public:
    X11UI(unsigned width = 1000, unsigned height = 720);
    ~X11UI();

    bool initialize();
    bool is_valid() const;
    UICommand poll_event();
    void draw(const UIDisplayState& state);

private:
    Display* display_;
    Window window_;
    GC gc_;
    Font font_;
    int screen_;
    unsigned width_;
    unsigned height_;

    void draw_text(int x, int y, const std::string& text);
    void fill_rect(unsigned x, unsigned y, unsigned width, unsigned height, unsigned long color);
    void draw_time_graph(const std::vector<int16_t>& samples,
                         unsigned x, unsigned y,
                         unsigned width, unsigned height);
    void draw_frequency_graph(const std::vector<double>& magnitudes,
                              unsigned sample_rate,
                              std::size_t fft_size,
                              unsigned x, unsigned y,
                              unsigned width, unsigned height);
};
