#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "audio_capture.h"

class FileAudioCapture : public IAudioCapture {
public:
    FileAudioCapture(std::string filename, std::size_t frames_per_period);
    ~FileAudioCapture() override;

    bool open() override;
    int read(int16_t* buffer, std::size_t frames) override;
    void close() override;
    std::string error_message(int error_code) const override;
    long get_latency_ms() const override;
    unsigned get_sample_rate() const override;

private:
    bool open_wav();
    bool open_mp3();

private:
    std::string filename_;
    std::size_t frames_per_period_;
    std::vector<int16_t> audio_data_;
    std::size_t current_pos_;
    bool eof_;
    unsigned sample_rate_;
};