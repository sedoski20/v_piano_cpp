#pragma once

#include <cstddef>
#include <cstdint>
#include <string>

class IAudioCapture {
public:
    virtual ~IAudioCapture() = default;

    virtual bool open() = 0;
    virtual int read(int16_t* buffer, std::size_t frames) = 0;
    virtual void close() = 0;
    virtual std::string error_message(int error_code) const = 0;
    virtual long get_latency_ms() const = 0;
    virtual unsigned get_sample_rate() const = 0;
};

class AlsaAudioCapture : public IAudioCapture {
public:
    AlsaAudioCapture(std::string device = "default",
                     unsigned sample_rate = 48000,
                     unsigned channels = 1,
                     std::size_t frames_per_period = 1024);
    ~AlsaAudioCapture() override;

    bool open() override;
    int read(int16_t* buffer, std::size_t frames) override;
    void close() override;
    std::string error_message(int error_code) const override;
    long get_latency_ms() const override;
    unsigned get_sample_rate() const override;

private:
    std::string device_;
    unsigned sample_rate_;
    unsigned channels_;
    std::size_t frames_per_period_;
    void* handle_;
};
