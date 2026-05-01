#include <iostream>
#include <memory>
#include <vector>
#include <string>
#include <map>
#include <filesystem>
#include <algorithm>

#include "audio_capture.h"
#include "file_audio_capture.h"
#include "visualizer.h"
#include "fft_processor.h"
#include "note_detector.h"

namespace fs = std::filesystem;

constexpr std::size_t FRAMES = 1024;

// Function to parse note from filename
std::string parse_expected_note(const std::string& filename) {
    // Extract base name without extension
    std::string base = filename.substr(0, filename.find_last_of("."));
    
    // Remove suffixes like -1, f, s
    // For example, C.mp3 -> C, C_1.mp3 -> C_1, Cs.mp3 -> Cs
    // But for testing, we need to map to standard note names
    
    // The repo uses specific naming, we need to map to our note names
    // For example, C.mp3 is C4, A.mp3 is A4, etc.
    
    // From the README, the sequence is A_2 B_2 C_1 D_1 ... A B c d ... c^1 ...
    // But for simplicity, let's assume the base name is the note
    
    // Actually, looking at files: C.mp3, D.mp3, E.mp3, F.mp3, G.mp3, A.mp3, B.mp3, c.mp3, d.mp3, etc.
    // And cc.mp3 is C5, etc.
    
    // Our note detector uses C4, D4, etc.
    // So we need a mapping.
    
    std::map<std::string, std::string> note_map = {
        {"C", "C4"}, {"D", "D4"}, {"E", "E4"}, {"F", "F4"}, {"G", "G4"}, {"A", "A4"}, {"B", "B4"},
        {"c", "C5"}, {"d", "D5"}, {"e", "E5"}, {"f", "F5"}, {"g", "G5"}, {"a", "A5"}, {"b", "B5"},
        {"cc", "C6"}, {"dd", "D6"}, {"ee", "E6"}, {"ff", "F6"}, {"gg", "G6"}, {"aa", "A6"}, {"bb", "B6"},
        {"c1", "C6"}, {"d1", "D6"}, {"e1", "E6"}, {"f1", "F6"}, {"g1", "G6"}, {"a1", "A6"}, {"b1", "B6"},
        {"c2", "C7"}, {"d2", "D7"}, {"e2", "E7"}, {"f2", "F7"}, {"g2", "G7"}, {"a2", "A7"}, {"b2", "B7"},
        {"c3", "C8"}, {"d3", "D8"}, {"e3", "E8"}, {"f3", "F8"}, {"g3", "G8"}, {"a3", "A8"}, {"b3", "B8"},
        {"c4", "C8"}, {"d4", "D8"}, {"e4", "E8"}, {"f4", "F8"}, {"g4", "G8"}, {"a4", "A8"}, {"b4", "B8"},
        {"c5", "C8"}, // assuming
        // And sharps/flats
        {"Cs", "C#4"}, {"Ds", "D#4"}, {"Fs", "F#4"}, {"Gs", "G#4"}, {"As", "A#4"},
        {"cs", "C#5"}, {"ds", "D#5"}, {"fs", "F#5"}, {"gs", "G#5"}, {"as", "A#5"},
        // Flats
        {"Df", "D♭4"}, {"Ef", "E♭4"}, {"Gf", "G♭4"}, {"Af", "A♭4"}, {"Bf", "B♭4"},
        {"df", "D♭5"}, {"ef", "E♭5"}, {"gf", "G♭5"}, {"af", "A♭5"}, {"bf", "B♭5"},
        // And so on for higher octaves
    };
    
    auto it = note_map.find(base);
    if (it != note_map.end()) {
        return it->second;
    }
    
    // If not found, return the base as is
    return base;
}

int main() {
    std::string repo_path = "/home/sedoski/dev/piano-sound-samples/sound_keyboard_staff";
    
    // Find all MP3 files
    std::vector<std::string> mp3_files;
    for (const auto& entry : fs::directory_iterator(repo_path)) {
        if (entry.path().extension() == ".mp3") {
            mp3_files.push_back(entry.path().string());
        }
    }
    
    std::sort(mp3_files.begin(), mp3_files.end());
    
    // Limit to first 10 for testing
    if (mp3_files.size() > 10) {
        mp3_files.resize(10);
    }
    
    auto fft_processor = std::make_unique<FFTW3Processor>();
    if (!fft_processor->initialize(FRAMES)) {
        std::cerr << "Failed to initialize FFT processor." << std::endl;
        return 1;
    }
    
    auto note_detector = std::make_unique<NoteDetector>();
    
    int total_tests = 0;
    int correct = 0;
    
    for (const auto& file : mp3_files) {
        std::string expected_note = parse_expected_note(fs::path(file).filename().string());
        
        auto capture = std::make_unique<FileAudioCapture>(file, FRAMES);
        if (!capture->open()) {
            std::cerr << "Failed to open " << file << std::endl;
            continue;
        }
        
        std::vector<int16_t> buffer(FRAMES);
        std::map<std::string, int> note_counts;
        
        // Process the file
        while (true) {
            int framesRead = capture->read(buffer.data(), buffer.size());
            if (framesRead <= 0) break;
            
            // No noise gate for test
            
            auto magnitudes = fft_processor->process(std::vector<int16_t>(buffer.begin(), buffer.begin() + framesRead));
            Note detected_note = note_detector->detect_note(magnitudes, capture->get_sample_rate(), FRAMES);
            
            if (!detected_note.name.empty()) {
                note_counts[detected_note.name]++;
            }
        }
        
        // Find most frequent note
        std::string most_frequent_note;
        int max_count = 0;
        for (const auto& [note, count] : note_counts) {
            if (count > max_count) {
                max_count = count;
                most_frequent_note = note;
            }
        }
        
        std::cout << "File: " << fs::path(file).filename().string() 
                  << " | Expected: " << expected_note 
                  << " | Detected: " << most_frequent_note  << "count: " << max_count
                  << " | Correct: " << (most_frequent_note == expected_note ? "YES" : "NO") 
                  << std::endl;
        
        total_tests++;
        if (most_frequent_note == expected_note) correct++;
    }
    
    std::cout << "Total tests: " << total_tests << ", Correct: " << correct << ", Accuracy: " << (double)correct / total_tests * 100 << "%" << std::endl;
    
    return 0;
}