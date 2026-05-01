# v_piano_cpp

A lightweight ALSA-based piano audio capture and visualization application written in C++ with FFT-based frequency-domain display and note detection.

## Features

- Live audio capture from ALSA input devices
- Select and switch input devices before starting capture
- Time-domain waveform and frequency-domain spectrum visualization
- Frequency bar chart with scale labels
- Note detection from FFT analysis with latency and processing timing display
- Minimal X11-based UI for high performance on Linux

## Requirements

- Linux with ALSA support
- X11 development headers
- FFTW3
- libsndfile
- libmpg123
- CMake 3.16+
- A C++17 compiler

## Build

```bash
mkdir -p build
cd build
cmake ..
make -j$(nproc)
```

## Run

```bash
./build/v_piano_app
```

Controls

- `Up` / `Down` : select input device
- `Enter` : activate selected device
- `T` : switch to time-domain view
- `F` : switch to frequency-domain view
- `R` : refresh device list
- `Q` / `Esc` : quit

## Notes

- The app uses FFTW to compute frequency magnitudes and applies a simple note detection algorithm.
- A minimum threshold is used to suppress false note detection from background noise.

## Testing

An integration test target is available:

```bash
./build/v_piano_test
```
