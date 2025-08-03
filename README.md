# SIDRack - VCV Rack SID Chip Emulation Plugin

A faithful emulation of the legendary MOS Technology 6581 SID chip for VCV Rack, bringing the iconic sound of the Commodore 64 to your modular synthesizer setup.

## Features

### 3 Independent Voices
- **Frequency Control**: Per-voice frequency with CV input
- **Pulse Width Modulation**: Variable pulse width (0-100%) with CV control
- **ADSR Envelopes**: Attack, Decay, Sustain, Release with authentic SID timing
- **Gate Input**: Individual gate control for each voice

### Authentic SID Waveforms
- **Triangle Wave**: With ring modulation support
- **Sawtooth Wave**: Anti-aliased using PolyBLEP algorithm
- **Pulse Wave**: Variable duty cycle with anti-aliasing
- **Noise**: 23-bit LFSR matching original SID implementation

### Voice Modulation
- **Ring Modulation**: Voice 1 ↔ Voice 3, Voice 2 ↔ Voice 1, Voice 3 ↔ Voice 2
- **Hard Sync**: Oscillator synchronization between voices
- **Combined Waveforms**: Multiple waveforms can be active simultaneously

### Multimode Filter
- **Filter Types**: Low-pass, High-pass, Band-pass
- **11-bit Cutoff**: 30Hz to 12kHz range with CV control
- **4-bit Resonance**: From subtle to self-oscillation
- **External Audio Input**: Process external signals through the SID filter

### Modern Enhancements
- **Polyphony Support**: Use multiple instances for polyphonic arrangements
- **High-Quality Anti-Aliasing**: Maintains authentic sound while preventing artifacts
- **Optimized Performance**: SIMD processing and lookup tables for real-time use
- **CV Integration**: Full voltage control over all parameters

## Installation

### From VCV Rack Library
1. Open VCV Rack
2. Go to Library > Browse
3. Search for "SIDRack"
4. Click Install

### Manual Installation
1. Download the latest release from [GitHub Releases](https://github.com/yourusername/SIDRack/releases)
2. Extract to your VCV Rack plugins directory:
   - **Mac**: `~/Library/Application Support/Rack2/plugins-mac-x64/`
   - **Windows**: `%LOCALAPPDATA%/Rack2/plugins-win-x64/`
   - **Linux**: `~/.local/share/Rack2/plugins-linux-x64/`

## Usage

### Basic Operation
1. **Add the Module**: Right-click in Rack and select "SIDRack" from the browser
2. **Connect Audio**: Patch the MIXED OUTPUT to your audio interface or mixer
3. **Control Pitch**: Connect a sequencer or keyboard to VOICE 1-3 PITCH inputs
4. **Trigger Envelopes**: Send gate signals to VOICE 1-3 GATE inputs
5. **Shape the Sound**: Adjust filter cutoff and resonance to taste

### Advanced Techniques
- **Classic SID Bass**: Use Voice 1 with pulse wave, short decay, and filter resonance
- **Lead Sounds**: Combine sawtooth and pulse waves with ring modulation
- **Percussion**: Use noise waveform with fast envelopes
- **Filter Sweeps**: Modulate filter cutoff with LFOs or envelopes
- **External Processing**: Send drum machines or samples through the SID filter

### Panel Layout
- **Top Section**: Voice 1 controls (Frequency, Pulse Width, ADSR)
- **Middle Section**: Voice 2 controls
- **Bottom Section**: Voice 3 controls
- **Right Side**: Filter controls (Cutoff, Resonance, Mode)
- **Outputs**: Individual voice outputs + mixed output + filtered output

## Technical Specifications

- **Sample Rate**: 44.1kHz to 192kHz supported
- **Bit Depth**: 32-bit floating point processing
- **Polyphony**: 16 channels when used with polyphonic cables
- **CPU Usage**: Optimized for real-time performance
- **Latency**: < 1ms processing delay

## Building from Source

### Prerequisites
- VCV Rack SDK 2.0+
- C++11 compatible compiler
- Git

### Build Instructions
```bash
git clone https://github.com/yourusername/SIDRack.git
cd SIDRack
export RACK_DIR=/path/to/rack-sdk
make
make install
```

## Compatibility

- **VCV Rack**: Version 2.0 and above
- **Operating Systems**: macOS 10.13+, Windows 10, Linux (Ubuntu 18.04+)
- **CPU**: x64 architecture required

## Contributing

We welcome contributions! Please see [CONTRIBUTING.md](CONTRIBUTING.md) for guidelines.

### Development Setup
1. Fork the repository
2. Clone your fork locally
3. Set up the VCV Rack SDK
4. Make your changes
5. Test thoroughly
6. Submit a pull request

## License

This project is licensed under the MIT License - see the [LICENSE](LICENSE) file for details.

## Acknowledgments

- **MOS Technology**: For creating the legendary 6581 SID chip
- **reSIDfp Project**: For reference implementation and research
- **VCV Rack Community**: For the amazing modular synthesis platform
- **Commodore 64 Musicians**: For decades of inspiring SID music

## Support

- **Issues**: Report bugs on [GitHub Issues](https://github.com/yourusername/SIDRack/issues)
- **Discussions**: Join the conversation on [VCV Rack Community Forum](https://community.vcvrack.com/)
- **Documentation**: Visit our [Wiki](https://github.com/yourusername/SIDRack/wiki) for detailed guides

## Changelog

### Version 2.0.0
- Initial release
- Full SID chip emulation with 3 voices
- Multimode filter implementation
- Modern VCV Rack 2.0 compatibility
- Anti-aliased oscillators
- Ring modulation and hard sync
- External audio input support

---

*SIDRack brings the legendary sound of 8-bit computing to modern modular synthesis. Long live the SID!*