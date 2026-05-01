#include <cstdint>
#include <cstring>
#include <iostream>
#include <memory>
#include <vector>
#include <string>
#include <algorithm>
#include <unistd.h>

#include <alsa/asoundlib.h>

#include "audio_capture.h"
#include "fft_processor.h"
#include "fft_filter.h"
#include "note_detector.h"
#include "ui_x11.h"

constexpr unsigned SAMPLE_RATE = 48000;
constexpr std::size_t FRAMES = 4096;

std::vector<std::string> list_capture_devices()
{
    std::vector<std::string> devices;
    void** hints = nullptr;
    int err = snd_device_name_hint(-1, "pcm", &hints);
    if (err != 0) {
        std::cerr << "Failed to get ALSA device hints: " << snd_strerror(err) << std::endl;
        return devices;
    }

    for (void** hint = hints; *hint; ++hint) {
        char* name = snd_device_name_get_hint(*hint, "NAME");
        char* ioid = snd_device_name_get_hint(*hint, "IOID");
        if (name && (!ioid || strcmp(ioid, "Input") == 0 || strcmp(ioid, "None") == 0)) {
            devices.push_back(name);
        }
        if (name) {
            free(name);
        }
        if (ioid) {
            free(ioid);
        }
    }
    snd_device_name_free_hint(hints);

    devices.insert(devices.begin(), "pipewire");
    devices.insert(devices.begin(), "default");
    std::sort(devices.begin(), devices.end());
    devices.erase(std::unique(devices.begin(), devices.end()), devices.end());
    return devices;
}

std::unique_ptr<AlsaAudioCapture> open_capture_device(const std::string& device)
{
    auto capture = std::make_unique<AlsaAudioCapture>(device, SAMPLE_RATE, 1, FRAMES);
    if (!capture->open()) {
        return nullptr;
    }
    return capture;
}

void clamp_device_selection(UIDisplayState& state)
{
    if (state.devices.empty()) {
        state.selected_device_index = -1;
        state.active_device_index = -1;
        return;
    }
    if (state.selected_device_index < 0) {
        state.selected_device_index = 0;
    }
    if (state.selected_device_index >= static_cast<int>(state.devices.size())) {
        state.selected_device_index = static_cast<int>(state.devices.size()) - 1;
    }
    if (state.active_device_index >= static_cast<int>(state.devices.size())) {
        state.active_device_index = -1;
    }
}

int main()
{
    X11UI ui(1000, 720);
    if (!ui.initialize()) {
        std::cerr << "Failed to initialize X11 UI. Ensure X11 is available." << std::endl;
        return 1;
    }

    UIDisplayState state;
    state.devices = list_capture_devices();
    state.selected_device_index = 0;
    state.active_device_index = -1;
    state.frequency_mode = true;
    state.status_message = "Up/Down select device, ENTER open, T/F switch mode, R refresh, Q quit.";
    state.waveform.assign(FRAMES, 0);
    state.magnitudes.assign(FRAMES / 2 + 1, 0.0);
    clamp_device_selection(state);

    auto fft_processor = std::make_unique<FFTW3Processor>();
    if (!fft_processor->initialize(FRAMES)) {
        std::cerr << "Failed to initialize FFT processor." << std::endl;
        return 1;
    }

    NoteDetector note_detector;
    FFTWHighPassFilter fft_filter(FRAMES, SAMPLE_RATE, 30.0);
    if (!fft_filter.valid()) {
        std::cerr << "Failed to initialize FFT filter." << std::endl;
        return 1;
    }

    std::unique_ptr<AlsaAudioCapture> capture;
    std::vector<int16_t> buffer(FRAMES, 0);
    bool running = true;
    bool redraw = true;

    while (running) {
        UICommand command = ui.poll_event();
        switch (command) {
            case UICommand::Quit:
                running = false;
                break;
            case UICommand::RefreshDevices:
                state.devices = list_capture_devices();
                state.status_message = "Device list refreshed.";
                clamp_device_selection(state);
                redraw = true;
                break;
            case UICommand::OpenSelectedDevice:
                if (state.selected_device_index >= 0 && state.selected_device_index < static_cast<int>(state.devices.size())) {
                    auto new_capture = open_capture_device(state.devices[state.selected_device_index]);
                    if (new_capture) {
                        capture = std::move(new_capture);
                        state.active_device_index = state.selected_device_index;
                        state.status_message = "Opened " + state.devices[state.selected_device_index] + ".";
                        redraw = true;
                    } else {
                        state.status_message = "Unable to open device: " + state.devices[state.selected_device_index];
                        redraw = true;
                    }
                }
                break;
            case UICommand::SelectPreviousDevice:
                if (!state.devices.empty()) {
                    state.selected_device_index = std::max(0, state.selected_device_index - 1);
                    redraw = true;
                }
                break;
            case UICommand::SelectNextDevice:
                if (!state.devices.empty()) {
                    state.selected_device_index = std::min(static_cast<int>(state.devices.size()) - 1, state.selected_device_index + 1);
                    redraw = true;
                }
                break;
            case UICommand::SwitchToTimeMode:
                state.frequency_mode = false;
                state.status_message = "Switched to time-domain view.";
                redraw = true;
                break;
            case UICommand::SwitchToFrequencyMode:
                state.frequency_mode = true;
                state.status_message = "Switched to frequency-domain view.";
                redraw = true;
                break;
            case UICommand::Redraw:
                redraw = true;
                break;
            default:
                break;
        }

        if (capture) {
            int framesRead = capture->read(buffer.data(), buffer.size());
            if (framesRead > 0) {
                state.waveform.assign(buffer.begin(), buffer.begin() + framesRead);
                if (state.waveform.size() < FRAMES) {
                    state.waveform.resize(FRAMES, 0);
                }

                fft_filter.apply(state.waveform);
                state.magnitudes = fft_processor->process(state.waveform);
                state.detected_note = note_detector.detect_note(state.magnitudes, SAMPLE_RATE, FRAMES);
                state.latency_ms = capture->get_latency_ms();
                state.fft_time_us = fft_processor->get_processing_time_us();
                state.status_message = "Receiving audio from " + state.devices[state.active_device_index] + ".";
                redraw = true;
            } else if (framesRead == -EPIPE) {
                state.status_message = "ALSA overrun detected.";
                redraw = true;
            } else if (framesRead < 0) {
                state.status_message = "Read error: " + capture->error_message(framesRead);
                redraw = true;
            }
        }

        if (redraw) {
            ui.draw(state);
            redraw = false;
        }

        usleep(10000);
    }

    return 0;
}
