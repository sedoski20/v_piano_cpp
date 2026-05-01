#include "note_detector.h"

#include <algorithm>
#include <cmath>
#include <limits>

NoteDetector::NoteDetector() {
    // Generate note frequencies from A0 to C8 (piano range)
    const double A4 = 440.0;
    const int A4_KEY = 48; // A4 is key 48 when A0 is key 0

    // Note names in chromatic scale and frequency mapping from A0
    const std::vector<std::string> note_names = {
        "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"
    };

    for (int key = 0; key < 88; ++key) {
        double frequency = A4 * std::pow(2.0, (key - A4_KEY) / 12.0);
        int note_index = (9 + key) % 12;
        int octave = (9 + key) / 12;

        std::string note_name = note_names[note_index] + std::to_string(octave);
        note_frequencies_.emplace_back(note_name, frequency);
    }
}

Note NoteDetector::detect_note(const std::vector<double>& magnitudes, 
                              unsigned sample_rate, 
                              std::size_t fft_size) const {
    if (magnitudes.empty()) {
        return {"", 0.0, 0};
    }
    
    // Limit to audio frequency range (20 Hz - 10 kHz)
    double freq_resolution = static_cast<double>(sample_rate) / fft_size;
    std::size_t min_bin = static_cast<std::size_t>(20.0 / freq_resolution);
    std::size_t max_bin = static_cast<std::size_t>(10000.0 / freq_resolution);
    max_bin = std::min(max_bin, magnitudes.size() - 1);
    
    if (min_bin >= max_bin) {
        return {"", 0.0, 0};
    }
    
    // Extract magnitudes in frequency range
    std::vector<double> audio_magnitudes(magnitudes.begin() + min_bin, 
                                        magnitudes.begin() + max_bin + 1);
    
    // Find the maximum magnitude in audio range
    double max_magnitude = *std::max_element(audio_magnitudes.begin(), audio_magnitudes.end());
    const double minimum_note_magnitude = 40.0;
    if (max_magnitude < minimum_note_magnitude) {
        return {"", 0.0, 0};
    }

    // Use the strongest peak in the audio band as the detected frequency bin.
    auto max_it = std::max_element(audio_magnitudes.begin(), audio_magnitudes.end());
    std::size_t fundamental_bin = std::distance(audio_magnitudes.begin(), max_it) + min_bin;

    // Convert bin to frequency
    double frequency = bin_to_frequency(fundamental_bin, sample_rate, fft_size);

    // Map to closest note
    return frequency_to_note(frequency);
}

double NoteDetector::bin_to_frequency(std::size_t bin, unsigned sample_rate, std::size_t fft_size) const {
    return static_cast<double>(bin) * sample_rate / fft_size;
}

Note NoteDetector::frequency_to_note(double frequency) const {
    if (frequency <= 0.0) {
        return {"", 0.0, 0};
    }
    
    static const std::vector<std::string> note_names = {
        "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"
    };

    double semitone_offset = 12.0 * std::log2(frequency / 440.0);
    int midi_note = static_cast<int>(std::round(semitone_offset)) + 69;
    int note_index = ((midi_note % 12) + 12) % 12;
    int octave = midi_note / 12 - 1;
    double closest_frequency = 440.0 * std::pow(2.0, (midi_note - 69) / 12.0);
    std::string note_name = note_names[note_index] + std::to_string(octave);
    return {note_name, closest_frequency, octave};
}