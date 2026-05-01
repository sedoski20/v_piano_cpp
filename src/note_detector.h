#pragma once

#include <string>
#include <vector>
#include <utility>

struct Note {
    std::string name;
    double frequency;
    int octave;
};

class NoteDetector {
public:
    NoteDetector();
    
    Note detect_note(const std::vector<double>& magnitudes, 
                    unsigned sample_rate, 
                    std::size_t fft_size) const;

private:
    std::vector<std::pair<std::string, double>> note_frequencies_;
    
    double bin_to_frequency(std::size_t bin, unsigned sample_rate, std::size_t fft_size) const;
    Note frequency_to_note(double frequency) const;
};