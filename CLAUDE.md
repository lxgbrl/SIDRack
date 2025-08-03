# VCV Rack SID Chip Emulation Plugin - Project Memory

## Project Overview
Creating a VCV Rack plugin that accurately emulates the MOS Technology 6581 SID chip with 3 independent voices, featuring all core SID capabilities including waveforms, modulation, ADSR envelopes, multimode filtering, and external audio input.

## Key Technical Goals
- **Authenticity**: Accurate SID chip behavior and sound characteristics
- **Performance**: Real-time processing optimized for VCV Rack
- **Compatibility**: Cross-platform support (Mac, Windows, Linux)
- **Modern Features**: Polyphony support and CV integration

## Development Environment Setup Status
- **Target Platforms**: Mac (primary), Windows, Linux
- **SDK Path**: `/Users/Alex/Documents/PROJEKTE/Rack-SDK` (current working directory)
- **Plugin Installation Path**: `/Users/Alex/Library/Application Support/Rack2/plugins-mac-arm64`
- **Required Tools**: git, cmake, pkg-config (via Homebrew on Mac)

## Core Technical Architecture

### SID Chip Specifications
- **3 Independent Voices**: Each with frequency, pulse width, ADSR, waveform selection
- **4 Waveforms**: Triangle, Sawtooth, Pulse, Noise (23-bit LFSR)
- **Modulation**: Ring modulation and hard sync between voices (1↔3, 2↔1, 3↔2)
- **Filter**: Multimode (LP/HP/BP) with 11-bit cutoff, 4-bit resonance
- **Clock Rate**: 1 MHz base frequency
- **External Input**: Hardware audio integration capability

### Project Structure
```
SIDRack/
├── plugin.json          # Plugin manifest
├── plugin.dylib         # Compiled dynamic library (after build)
├── res/                 # Resources folder
│   └── SIDModule.svg    # Panel graphics
├── src/                 # Source files (for development)
│   ├── plugin.cpp       # Plugin entry point
│   ├── SIDModule.cpp    # Main SID module implementation
│   ├── SIDChip.hpp      # SID chip emulation core
│   ├── SIDVoice.hpp     # Individual voice implementation
│   └── SIDFilter.hpp    # Filter implementation
└── Makefile            # Build configuration
```

## Implementation Strategy

### DSP Algorithms
- **Anti-Aliasing**: PolyBLEP for sawtooth and pulse waves
- **Triangle Wave**: Phase accumulator with MSB inversion, ring mod support
- **Noise**: 23-bit LFSR with SID-specific tap points
- **ADSR**: Exponential curves with SID timing values
- **Filter**: State variable topology for multimode operation

### VCV Rack Integration
- **Module Parameters**: 3 voices × (freq, PW, ADSR) + filter controls
- **CV Inputs**: Pitch, gate, pulse width, filter cutoff per voice
- **Outputs**: Individual voice outputs + mixed + filtered
- **UI**: 5-6HP panel with grouped voice controls and filter section

### Performance Optimization
- **SIMD Processing**: Float_4 for multiple voice processing
- **Process Division**: Non-critical updates at 1/16 audio rate
- **Lookup Tables**: Pre-computed expensive functions (exp, sin)
- **Memory Management**: Efficient state serialization

## Development Roadmap ✅ PHASE 1 COMPLETED!

### Phase 1: Core Foundation ✅ COMPLETED
- ✅ Setup development environment and basic module structure
- ✅ Build working VCV Rack plugin with basic SID functionality  
- ✅ Successfully compiled and installed plugin to VCV Rack
- ✅ Created proper project structure with working Makefile
- ✅ Plugin now appears in VCV Rack and is ready for testing

### Phase 2: SID Accuracy (2-3 weeks)
- [ ] Implement SID-specific waveforms (triangle, noise LFSR)
- [ ] Add ring modulation and hard sync between voices
- [ ] Implement multimode filter with state variable topology
- [ ] Add external audio input processing

### Phase 3: Optimization and Polish (2-3 weeks)
- [ ] Optimize for real-time performance using SIMD and lookup tables
- [ ] Design and implement UI panel with proper component layout
- [ ] Add polyphony support for modern VCV Rack usage
- [ ] Implement preset system and state management

### Phase 4: Advanced Features (1-2 weeks)
- [ ] Add 6581 vs 8580 filter modes for authenticity options
- [ ] Implement parameter automation for complex modulation
- [ ] Add performance monitoring and CPU optimization
- [ ] Create comprehensive documentation and examples

## Critical Implementation Details

### Register Layout Emulation
```
Voice 1: $D400-$D406 (freq_lo, freq_hi, pw_lo, pw_hi, control, attack_decay, sustain_release)
Voice 2: $D407-$D40D
Voice 3: $D40E-$D414
Filter:  $D415-$D418 (cutoff_lo, cutoff_hi, res_filt, mode_vol)
```

### Voice Interconnections
- Voice 1 ↔ Voice 3 (ring mod/sync)
- Voice 2 ↔ Voice 1 (ring mod/sync)  
- Voice 3 ↔ Voice 2 (ring mod/sync)

### Panel Specifications
- **Size**: 25.4mm (5HP) or 30.48mm (6HP) width × 128.5mm (3U) height
- **Layout**: Grouped voice controls, filter section, mixed output
- **Color Coding**: Inputs (green), outputs (blue), parameters (red)

## Validation Criteria
- [ ] Compare against reSIDfp reference implementation for accuracy
- [ ] Test with real SID music files to verify characteristic sound
- [ ] Performance benchmark against other VCV Rack synthesizers
- [ ] Cross-platform compatibility testing

## Build Configuration
- **Compiler**: C++11 standard, -O3 optimization
- **Dependencies**: VCV Rack SDK 2.0+
- **Build Output**: plugin.dylib (Mac), plugin.dll (Windows), plugin.so (Linux)
- **Installation**: Copy plugin.dylib, plugin.json, and res/ to VCV Rack plugins directory
- **Distribution**: Cross-platform plugin packages

## Notes and Considerations
- Balance between authentic SID limitations and modern usability
- Consider CPU usage - SID emulation can be computationally intensive
- Maintain VCV Rack design standards and user experience expectations
- Plan for future enhancements (multiple SID chips, additional SID variants)

---
*This document tracks the implementation progress and key decisions for the SID chip emulation plugin project.*