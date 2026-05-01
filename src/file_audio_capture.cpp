#include "file_audio_capture.h"

#include <sndfile.h>
#include <mpg123.h>
#include <iostream>
#include <cstring>
#include <algorithm>

FileAudioCapture::FileAudioCapture(std::string filename, std::size_t frames_per_period)
    : filename_(std::move(filename)),
      frames_per_period_(frames_per_period),
      current_pos_(0),
      eof_(false),
      sample_rate_(0) {}

FileAudioCapture::~FileAudioCapture() {
    close();
}

bool FileAudioCapture::open() {
    std::string ext = filename_.substr(filename_.find_last_of(".") + 1);
    std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
    
    if (ext == "mp3") {
        return open_mp3();
    } else {
        return open_wav();
    }
}

bool FileAudioCapture::open_wav() {
    SF_INFO sfinfo;
    memset(&sfinfo, 0, sizeof(sfinfo));
    
    SNDFILE* file = sf_open(filename_.c_str(), SFM_READ, &sfinfo);
    if (!file) {
        std::cerr << "Failed to open WAV file: " << sf_strerror(file) << std::endl;
        return false;
    }
    
    // Check format
    if (sfinfo.channels != 1) {
        std::cerr << "Only mono files supported" << std::endl;
        sf_close(file);
        return false;
    }
    
    sample_rate_ = sfinfo.samplerate;
    
    // Read all data
    audio_data_.resize(sfinfo.frames);
    sf_count_t read_frames = sf_read_short(file, audio_data_.data(), sfinfo.frames);
    if (read_frames != sfinfo.frames) {
        std::cerr << "Failed to read all frames" << std::endl;
        sf_close(file);
        return false;
    }
    
    sf_close(file);
    current_pos_ = 0;
    eof_ = false;
    return true;
}

bool FileAudioCapture::open_mp3() {
    mpg123_handle* mh = mpg123_new(NULL, NULL);
    if (!mh) {
        std::cerr << "Failed to create mpg123 handle" << std::endl;
        return false;
    }
    
    int err = mpg123_open(mh, filename_.c_str());
    if (err != MPG123_OK) {
        std::cerr << "Failed to open MP3 file: " << mpg123_strerror(mh) << std::endl;
        mpg123_delete(mh);
        return false;
    }
    
    // Force mono output
    err = mpg123_format_none(mh);
    if (err != MPG123_OK) {
        std::cerr << "Failed to reset format: " << mpg123_strerror(mh) << std::endl;
        mpg123_close(mh);
        mpg123_delete(mh);
        return false;
    }
    
    err = mpg123_format(mh, 44100, MPG123_MONO, MPG123_ENC_SIGNED_16);
    if (err != MPG123_OK) {
        std::cerr << "Failed to set format: " << mpg123_strerror(mh) << std::endl;
        mpg123_close(mh);
        mpg123_delete(mh);
        return false;
    }
    
    long rate;
    int channels, encoding;
    err = mpg123_getformat(mh, &rate, &channels, &encoding);
    if (err != MPG123_OK || channels != 1) {
        std::cerr << "Failed to get mono format" << std::endl;
        mpg123_close(mh);
        mpg123_delete(mh);
        return false;
    }
    
    sample_rate_ = rate;
    
    // Read all data
    size_t buffer_size = mpg123_outblock(mh);
    std::vector<unsigned char> buffer(buffer_size);
    size_t done;
    audio_data_.clear();
    
    while (mpg123_read(mh, buffer.data(), buffer_size, &done) == MPG123_OK) {
        if (done > 0) {
            // Convert to int16_t
            int16_t* samples = reinterpret_cast<int16_t*>(buffer.data());
            size_t num_samples = done / sizeof(int16_t);
            audio_data_.insert(audio_data_.end(), samples, samples + num_samples);
        }
    }
    
    mpg123_close(mh);
    mpg123_delete(mh);
    current_pos_ = 0;
    eof_ = false;
    return true;
}

int FileAudioCapture::read(int16_t* buffer, std::size_t frames) {
    if (eof_) {
        return -EAGAIN; // Or some error
    }
    
    std::size_t frames_to_read = std::min(frames, frames_per_period_);
    std::size_t available = audio_data_.size() - current_pos_;
    
    if (available == 0) {
        eof_ = true;
        return 0;
    }
    
    frames_to_read = std::min(frames_to_read, available);
    
    std::memcpy(buffer, &audio_data_[current_pos_], frames_to_read * sizeof(int16_t));
    current_pos_ += frames_to_read;
    
    return frames_to_read;
}

void FileAudioCapture::close() {
    audio_data_.clear();
    current_pos_ = 0;
    eof_ = false;
}

std::string FileAudioCapture::error_message(int error_code) const {
    return "File error: " + std::to_string(error_code);
}

long FileAudioCapture::get_latency_ms() const {
    return 0; // No latency for file input
}

unsigned FileAudioCapture::get_sample_rate() const {
    return sample_rate_;
}