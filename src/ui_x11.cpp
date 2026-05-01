#include "ui_x11.h"

#include <X11/Xlib.h>
#include <X11/keysym.h>
#include <cmath>
#include <algorithm>

namespace {
constexpr unsigned LEFT_PANEL_WIDTH = 380;
constexpr unsigned GRAPH_MARGIN = 16;
constexpr unsigned PANEL_PADDING = 14;
constexpr unsigned TITLE_Y = 28;
constexpr unsigned ROW_HEIGHT = 20;
constexpr unsigned GRAPH_LABEL_MARGIN = 16;
}

X11UI::X11UI(unsigned width, unsigned height)
    : display_(nullptr), window_(0), gc_(0), font_(0), screen_(0), width_(width), height_(height)
{
}

X11UI::~X11UI()
{
    if (display_) {
        if (font_) {
            XUnloadFont(display_, font_);
        }
        if (gc_) {
            XFreeGC(display_, gc_);
        }
        if (window_) {
            XDestroyWindow(display_, window_);
        }
        XCloseDisplay(display_);
    }
}

bool X11UI::initialize()
{
    display_ = XOpenDisplay(NULL);
    if (!display_) {
        return false;
    }

    screen_ = DefaultScreen(display_);
    window_ = XCreateSimpleWindow(display_, RootWindow(display_, screen_), 0, 0, width_, height_, 1,
                                   BlackPixel(display_, screen_), WhitePixel(display_, screen_));
    XSelectInput(display_, window_, ExposureMask | KeyPressMask | StructureNotifyMask);
    XMapWindow(display_, window_);
    XSync(display_, False);

    gc_ = XCreateGC(display_, window_, 0, nullptr);
    XSetForeground(display_, gc_, BlackPixel(display_, screen_));
    XSetBackground(display_, gc_, WhitePixel(display_, screen_));
    font_ = XLoadFont(display_, "fixed");
    if (!font_) {
        return false;
    }
    XSetFont(display_, gc_, font_);
    return true;
}

bool X11UI::is_valid() const
{
    return display_ != nullptr && window_ != 0 && gc_ != 0 && font_ != 0;
}

UICommand X11UI::poll_event()
{
    if (!display_ || XPending(display_) == 0) {
        return UICommand::NoAction;
    }

    XEvent event;
    XNextEvent(display_, &event);
    if (event.type == KeyPress) {
        KeySym key = XLookupKeysym(&event.xkey, 0);
        switch (key) {
            case XK_Q:
            case XK_Escape:
                return UICommand::Quit;
            case XK_Up:
                return UICommand::SelectPreviousDevice;
            case XK_Down:
                return UICommand::SelectNextDevice;
            case XK_Return:
            case XK_KP_Enter:
                return UICommand::OpenSelectedDevice;
            case XK_R:
            case XK_r:
                return UICommand::RefreshDevices;
            case XK_T:
            case XK_t:
                return UICommand::SwitchToTimeMode;
            case XK_F:
            case XK_f:
                return UICommand::SwitchToFrequencyMode;
            default:
                return UICommand::NoAction;
        }
    } else if (event.type == Expose) {
        return UICommand::Redraw;
    }

    return UICommand::NoAction;
}

void X11UI::draw(const UIDisplayState& state)
{
    fill_rect(0, 0, width_, height_, WhitePixel(display_, screen_));
    fill_rect(0, 0, LEFT_PANEL_WIDTH, height_, 0xF4F4F4UL);
    fill_rect(LEFT_PANEL_WIDTH, 0, width_ - LEFT_PANEL_WIDTH, height_, 0xFFFFFFUL);

    draw_text(PANEL_PADDING, TITLE_Y, "v_piano_cpp Monitor");
    draw_text(PANEL_PADDING, TITLE_Y + ROW_HEIGHT, state.status_message);
    draw_text(PANEL_PADDING, TITLE_Y + ROW_HEIGHT * 2, "Mode: " + std::string(state.frequency_mode ? "Frequency" : "Time"));
    draw_text(PANEL_PADDING, TITLE_Y + ROW_HEIGHT * 3,
              "Active device: " + (state.active_device_index >= 0 && state.active_device_index < static_cast<int>(state.devices.size())
                                  ? state.devices[state.active_device_index] : "None"));
    draw_text(PANEL_PADDING, TITLE_Y + ROW_HEIGHT * 4,
              "Latency: " + std::to_string(state.latency_ms >= 0 ? state.latency_ms : 0) + " ms");
    draw_text(PANEL_PADDING, TITLE_Y + ROW_HEIGHT * 5,
              "FFT time: " + std::to_string(state.fft_time_us >= 0 ? state.fft_time_us : 0) + " us");
    draw_text(PANEL_PADDING, TITLE_Y + ROW_HEIGHT * 6,
              "Detected note: " + (state.detected_note.name.empty() ? "-" : state.detected_note.name + " (" + std::to_string(static_cast<int>(state.detected_note.frequency)) + " Hz)"));

    draw_text(PANEL_PADDING, TITLE_Y + ROW_HEIGHT * 8, "Input devices:");
    unsigned device_y = TITLE_Y + ROW_HEIGHT * 9;
    for (unsigned index = 0; index < state.devices.size() && index < 14; ++index) {
        std::string label = (static_cast<int>(index) == state.selected_device_index ? "> " : "  ") + state.devices[index];
        if (static_cast<int>(index) == state.active_device_index) {
            label += " *";
        }
        draw_text(PANEL_PADDING, device_y + index * ROW_HEIGHT, label);
    }

    draw_text(PANEL_PADDING, height_ - ROW_HEIGHT * 3, "Controls: Up/Down select");
    draw_text(PANEL_PADDING, height_ - ROW_HEIGHT * 2, "ENTER open  R refresh");
    draw_text(PANEL_PADDING, height_ - ROW_HEIGHT * 1, "T time  F freq  Q quit");

    unsigned graph_x = LEFT_PANEL_WIDTH + GRAPH_MARGIN;
    unsigned graph_y = GRAPH_MARGIN;
    unsigned graph_w = width_ - graph_x - GRAPH_MARGIN;
    unsigned graph_h = height_ - graph_y - GRAPH_MARGIN;

    fill_rect(graph_x, graph_y, graph_w, graph_h, 0xE8F0FFUL);
    XSetForeground(display_, gc_, BlackPixel(display_, screen_));
    XDrawRectangle(display_, window_, gc_, static_cast<int>(graph_x), static_cast<int>(graph_y),
                   static_cast<unsigned>(graph_w), static_cast<unsigned>(graph_h));

    if (state.frequency_mode) {
        draw_frequency_graph(state.magnitudes, 48000u, 2048u, graph_x + GRAPH_LABEL_MARGIN,
                             graph_y + GRAPH_LABEL_MARGIN, graph_w - GRAPH_LABEL_MARGIN * 2,
                             graph_h - GRAPH_LABEL_MARGIN * 3);
        draw_text(graph_x + GRAPH_LABEL_MARGIN, graph_y + graph_h - GRAPH_LABEL_MARGIN,
                  "Frequency domain (80 Hz - 2000 Hz)");
    } else {
        draw_time_graph(state.waveform, graph_x + GRAPH_LABEL_MARGIN, graph_y + GRAPH_LABEL_MARGIN,
                        graph_w - GRAPH_LABEL_MARGIN * 2, graph_h - GRAPH_LABEL_MARGIN * 3);
        draw_text(graph_x + GRAPH_LABEL_MARGIN, graph_y + graph_h - GRAPH_LABEL_MARGIN,
                  "Time domain waveform");
    }

    XSync(display_, False);
}

void X11UI::draw_text(int x, int y, const std::string& text)
{
    XSetForeground(display_, gc_, BlackPixel(display_, screen_));
    XDrawString(display_, window_, gc_, x, y, text.c_str(), static_cast<int>(text.size()));
}

void X11UI::fill_rect(unsigned x, unsigned y, unsigned width, unsigned height, unsigned long color)
{
    XSetForeground(display_, gc_, color);
    XFillRectangle(display_, window_, gc_, static_cast<int>(x), static_cast<int>(y),
                   static_cast<unsigned>(width), static_cast<unsigned>(height));
}

void X11UI::draw_time_graph(const std::vector<int16_t>& samples,
                             unsigned x, unsigned y,
                             unsigned width, unsigned height)
{
    if (samples.empty() || width < 2 || height < 2) {
        return;
    }

    double max_value = 1.0;
    for (auto sample : samples) {
        max_value = std::max(max_value, static_cast<double>(std::abs(sample)));
    }

    unsigned point_count = std::min<unsigned>(samples.size(), width);
    unsigned step = std::max<std::size_t>(1, samples.size() / point_count);
    int center_y = static_cast<int>(y + height / 2);

    XSetForeground(display_, gc_, 0x001F7FUL);
    for (unsigned i = 0; i + 1 < point_count; ++i) {
        double left_value = samples[i * step] / max_value;
        double right_value = samples[(i + 1) * step] / max_value;
        int x1 = static_cast<int>(x + i * (width - 1) / (point_count - 1));
        int x2 = static_cast<int>(x + (i + 1) * (width - 1) / (point_count - 1));
        int y1 = center_y - static_cast<int>(left_value * (height / 2));
        int y2 = center_y - static_cast<int>(right_value * (height / 2));
        XDrawLine(display_, window_, gc_, x1, y1, x2, y2);
    }
}

void X11UI::draw_frequency_graph(const std::vector<double>& magnitudes,
                                  unsigned sample_rate,
                                  std::size_t fft_size,
                                  unsigned x, unsigned y,
                                  unsigned width, unsigned height)
{
    if (magnitudes.empty() || width < 4 || height < 4) {
        return;
    }

    double freq_resolution = static_cast<double>(sample_rate) / fft_size;
    std::size_t min_bin = static_cast<std::size_t>(80.0 / freq_resolution);
    std::size_t max_bin = static_cast<std::size_t>(2000.0 / freq_resolution);
    max_bin = std::min(max_bin, magnitudes.size() - 1);
    if (min_bin >= max_bin) {
        return;
    }

    std::vector<double> visible(magnitudes.begin() + min_bin, magnitudes.begin() + max_bin + 1);
    if (visible.empty()) {
        return;
    }

    const double reference_level = 1024.0;
    const double min_db = -70.0;
    const double max_db = 0.0;
    unsigned bar_count = static_cast<unsigned>(visible.size());
    unsigned bar_width = std::max<unsigned>(1, width / bar_count);

    XSetForeground(display_, gc_, 0x238E23UL);
    for (unsigned bar = 0; bar < bar_count; ++bar) {
        double magnitude = visible[bar];
        double db = 20.0 * std::log10(std::max(magnitude / reference_level, 1e-12));
        db = std::clamp(db, min_db, max_db);
        double normalized = (db - min_db) / (max_db - min_db);
        unsigned bar_height = static_cast<unsigned>(std::round(normalized * height));
        XFillRectangle(display_, window_, gc_,
                       static_cast<int>(x + bar * bar_width),
                       static_cast<int>(y + (height - bar_height)),
                       std::max<unsigned>(1, bar_width - 2),
                       bar_height);
    }

    // Frequency axis ticks and labels
    XSetForeground(display_, gc_, BlackPixel(display_, screen_));
    XDrawLine(display_, window_, gc_, static_cast<int>(x), static_cast<int>(y + height),
              static_cast<int>(x + width), static_cast<int>(y + height));
    const std::vector<double> tick_frequencies = {80.0, 250.0, 500.0, 1000.0, 2000.0};
    for (double tick_freq : tick_frequencies) {
        double position = (tick_freq - 80.0) / (2000.0 - 80.0);
        if (position < 0.0 || position > 1.0) {
            continue;
        }
        int tick_x = static_cast<int>(x + position * width);
        XDrawLine(display_, window_, gc_, tick_x, static_cast<int>(y + height), tick_x,
                  static_cast<int>(y + height + 8));
        std::string label = std::to_string(static_cast<int>(tick_freq));
        draw_text(tick_x - static_cast<int>(label.size() * 4), y + height + 24, label + " Hz");
    }
}
