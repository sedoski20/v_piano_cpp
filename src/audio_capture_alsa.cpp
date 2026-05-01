#include "audio_capture.h"

#include <alsa/asoundlib.h>
#include <cerrno>
#include <iostream>

AlsaAudioCapture::AlsaAudioCapture(std::string device,
                                   unsigned sample_rate,
                                   unsigned channels,
                                   std::size_t frames_per_period)
    : device_(std::move(device)),
      sample_rate_(sample_rate),
      channels_(channels),
      frames_per_period_(frames_per_period),
      handle_(nullptr) {}

AlsaAudioCapture::~AlsaAudioCapture() {
    close();
}

bool AlsaAudioCapture::open() {
    if (handle_) {
        return true;
    }

    snd_pcm_t* captureHandle = nullptr;
    int err = snd_pcm_open(&captureHandle, device_.c_str(), SND_PCM_STREAM_CAPTURE, 0);
    if (err < 0) {
        std::cerr << "Failed to open capture device: " << snd_strerror(err) << std::endl;
        return false;
    }

    snd_pcm_hw_params_t* hw_params;
    snd_pcm_hw_params_alloca(&hw_params);
    snd_pcm_hw_params_any(captureHandle, hw_params);

    err = snd_pcm_hw_params_set_access(captureHandle, hw_params, SND_PCM_ACCESS_RW_INTERLEAVED);
    if (err < 0) {
        std::cerr << "Failed to set access: " << snd_strerror(err) << std::endl;
        snd_pcm_close(captureHandle);
        return false;
    }

    err = snd_pcm_hw_params_set_format(captureHandle, hw_params, SND_PCM_FORMAT_S16_LE);
    if (err < 0) {
        std::cerr << "Failed to set format: " << snd_strerror(err) << std::endl;
        snd_pcm_close(captureHandle);
        return false;
    }

    err = snd_pcm_hw_params_set_channels(captureHandle, hw_params, channels_);
    if (err < 0) {
        std::cerr << "Failed to set channels: " << snd_strerror(err) << std::endl;
        snd_pcm_close(captureHandle);
        return false;
    }

    err = snd_pcm_hw_params_set_rate(captureHandle, hw_params, sample_rate_, 0);
    if (err < 0) {
        std::cerr << "Failed to set rate: " << snd_strerror(err) << std::endl;
        snd_pcm_close(captureHandle);
        return false;
    }

    snd_pcm_uframes_t period_size = frames_per_period_;
    err = snd_pcm_hw_params_set_period_size_near(captureHandle, hw_params, &period_size, 0);
    if (err < 0) {
        std::cerr << "Failed to set period size: " << snd_strerror(err) << std::endl;
        snd_pcm_close(captureHandle);
        return false;
    }

    // Set buffer size to 2 periods for low latency
    snd_pcm_uframes_t buffer_size = period_size * 4;
    err = snd_pcm_hw_params_set_buffer_size_near(captureHandle, hw_params, &buffer_size);
    if (err < 0) {
        std::cerr << "Failed to set buffer size: " << snd_strerror(err) << std::endl;
        snd_pcm_close(captureHandle);
        return false;
    }

    err = snd_pcm_hw_params(captureHandle, hw_params);
    if (err < 0) {
        std::cerr << "Failed to set hw params: " << snd_strerror(err) << std::endl;
        snd_pcm_close(captureHandle);
        return false;
    }

    handle_ = captureHandle;
    return true;
}

int AlsaAudioCapture::read(int16_t* buffer, std::size_t frames) {
    if (!handle_) {
        return -EINVAL;
    }

    int result = snd_pcm_readi(static_cast<snd_pcm_t*>(handle_), buffer, static_cast<snd_pcm_uframes_t>(frames));
    if (result == -EPIPE) {
        snd_pcm_prepare(static_cast<snd_pcm_t*>(handle_));
    }

    return result;
}

void AlsaAudioCapture::close() {
    if (!handle_) {
        return;
    }

    snd_pcm_close(static_cast<snd_pcm_t*>(handle_));
    handle_ = nullptr;
}

std::string AlsaAudioCapture::error_message(int error_code) const {
    return snd_strerror(error_code);
}

long AlsaAudioCapture::get_latency_ms() const {
    if (!handle_) {
        return -1;
    }

    snd_pcm_sframes_t delay_frames;
    int err = snd_pcm_delay(static_cast<snd_pcm_t*>(handle_), &delay_frames);
    if (err < 0) {
        return -1;
    }

    // Convert frames to milliseconds
    return static_cast<long>((delay_frames * 1000) / sample_rate_);
}
unsigned AlsaAudioCapture::get_sample_rate() const {
    return sample_rate_;
}