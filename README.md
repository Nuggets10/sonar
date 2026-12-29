# Sonar
Sonar is a lightweight TUI music player written in C++.

<p align="center">
  <img src="assets/screenshot.png" width="800" alt="Sonar music player interface">
</p>

## Features
- Equalizer: Five adjustable frequency bands (60Hz, 230Hz, 910Hz, 3.6kHz, 14.0kHz).
- Audio formats: MP3, WAV and FLAC.
- Playback modes: shuffle, sequential and repeat.
- Volume control with software amplification.
- Compact, keyboard driven TUI

## Installation
Pre-compiled binaries are available in the [Releases](https://github.com/Nuggets10/sonar/releases) tab.

If no binaries compatible with your system are available, please use the following instructions.
This same procedure applies in case you would like to compile the latest source code.

```bash
# Download git, make, a C++ compiler supporting C++17 and ncurses-devel using your package manager.

# Download the source code
git clone "https://github.com/Nuggets10/sonar.git"

# Navigate to the newly created directory
cd sonar

# Start the compilation process. 
make

# Install the executable system-wide
make install

# Start sonar in the current directory
sonar
```

## Contributing
All kinds of contributions are appreciated.
Please read [CONTRIBUTING.md](https://github.com/Nuggets10/sonar/blob/main/CONTRIBUTING.md) for the full documentation.

## License
Sonar is licensed under the [MIT license](https://github.com/Nuggets10/sonar/blob/main/LICENSE)

<img src="assets/licenseBanner.jpg" width="200" height="149" alt="MIT License">