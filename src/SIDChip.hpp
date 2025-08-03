#pragma once

#include <cstdint>
#include <cmath>

// SID Chip Core Emulation Header
// MOS Technology 6581 SID Chip Emulation for VCV Rack

namespace SIDRack {

// SID Register Layout Emulation
enum SIDRegisters {
    // Voice 1
    FREQ_LO_1 = 0x00, FREQ_HI_1 = 0x01,
    PW_LO_1 = 0x02, PW_HI_1 = 0x03,
    CONTROL_1 = 0x04, AD_1 = 0x05, SR_1 = 0x06,
    
    // Voice 2
    FREQ_LO_2 = 0x07, FREQ_HI_2 = 0x08,
    PW_LO_2 = 0x09, PW_HI_2 = 0x0A,
    CONTROL_2 = 0x0B, AD_2 = 0x0C, SR_2 = 0x0D,
    
    // Voice 3
    FREQ_LO_3 = 0x0E, FREQ_HI_3 = 0x0F,
    PW_LO_3 = 0x10, PW_HI_3 = 0x11,
    CONTROL_3 = 0x12, AD_3 = 0x13, SR_3 = 0x14,
    
    // Filter and global
    CUTOFF_LO = 0x15, CUTOFF_HI = 0x16,
    RES_FILT = 0x17, MODE_VOL = 0x18,
    
    // Read-only registers
    POT_X = 0x19, POT_Y = 0x1A,
    OSC3_RANDOM = 0x1B, ENV3 = 0x1C
};

// Control register bit definitions
enum ControlBits {
    GATE = 0x01,     // Gate bit
    SYNC = 0x02,     // Hard sync
    RING = 0x04,     // Ring modulation
    TEST = 0x08,     // Test bit (halts oscillator)
    TRIANGLE = 0x10, // Triangle waveform
    SAWTOOTH = 0x20, // Sawtooth waveform
    PULSE = 0x40,    // Pulse waveform
    NOISE = 0x80     // Noise waveform
};

// Filter mode bits
enum FilterBits {
    FILT_1 = 0x01,   // Filter voice 1
    FILT_2 = 0x02,   // Filter voice 2
    FILT_3 = 0x04,   // Filter voice 3
    FILTEX = 0x08,   // Filter external input
    LP = 0x10,       // Low pass
    BP = 0x20,       // Band pass
    HP = 0x40,       // High pass
    OFF3 = 0x80      // Disconnect voice 3
};

// SID Clock and Timing Implementation
class SIDClock {
public:
    static constexpr float SID_CLOCK_FREQ = 1000000.0f; // 1 MHz
    static constexpr float PHASE_SCALE = 16777216.0f;   // 2^24 for 24-bit phase accumulator
    
    // Convert SID frequency register to phase increment
    static float frequencyToIncrement(uint16_t sidFreq, float sampleRate) {
        // Fout = (Fn × Fclk/16,777,216) Hz
        float frequency = (sidFreq * SID_CLOCK_FREQ) / PHASE_SCALE;
        return frequency / sampleRate;
    }
    
    // Convert VCV Rack pitch (V/oct) to SID frequency register
    static uint16_t pitchToSIDFreq(float pitch) {
        // Convert pitch to frequency (C4 = 261.626 Hz at 0V)
        float frequency = 261.626f * std::pow(2.0f, pitch);
        // Convert to SID register value
        return static_cast<uint16_t>((frequency * PHASE_SCALE) / SID_CLOCK_FREQ);
    }
};

// SID Noise Generator (23-bit LFSR)
class SIDNoise {
private:
    uint32_t shiftRegister = 0x7FFFF8; // Initial non-zero value
    
public:
    void reset() {
        shiftRegister = 0x7FFFF8;
    }
    
    float generate() {
        // SID uses specific LFSR: bit 0 = bit 22 XOR bit 17
        uint32_t bit0 = ((shiftRegister >> 22) ^ (shiftRegister >> 17)) & 1;
        shiftRegister = ((shiftRegister << 1) | bit0) & 0x7FFFFF; // Keep 23 bits
        
        // Output uses bits 20,18,14,11,9,5,2,0
        uint32_t output = 
            ((shiftRegister >> 20) & 1) << 7 |
            ((shiftRegister >> 18) & 1) << 6 |
            ((shiftRegister >> 14) & 1) << 5 |
            ((shiftRegister >> 11) & 1) << 4 |
            ((shiftRegister >> 9) & 1) << 3 |
            ((shiftRegister >> 5) & 1) << 2 |
            ((shiftRegister >> 2) & 1) << 1 |
            ((shiftRegister >> 0) & 1) << 0;
        
        return (output / 127.5f) - 1.0f; // Convert to ±1.0
    }
    
    // Test bit functionality
    void setTest(bool test) {
        if (test) {
            shiftRegister = 0x7FFFF8; // Reset to known state
        }
    }
};

// Anti-Aliased Oscillator Core with PolyBLEP
class AntiAliasedOscillator {
private:
    float phase = 0.0f;
    float increment = 0.0f;
    bool lastSync = false;
    
    // Polynomial BLEP for anti-aliasing
    float polyBlep(float t) const {
        if (t < 0.0f) t += 1.0f;
        if (t > 1.0f) t -= 1.0f;
        
        if (t < increment) {
            t = t / increment - 1.0f;
            return t * t * t * (t * (t * 6.0f - 15.0f) + 10.0f);
        } else if (t > 1.0f - increment) {
            t = (t - 1.0f) / increment + 1.0f;
            return t * t * t * (t * (t * -6.0f - 15.0f) - 10.0f);
        }
        return 0.0f;
    }
    
public:
    void setFrequency(float freq, float sampleRate) {
        increment = freq / sampleRate;
        // Limit increment to prevent numerical issues
        if (increment > 0.5f) increment = 0.5f;
        if (increment < 0.0f) increment = 0.0f;
    }
    
    void sync(bool syncSignal) {
        // Hard sync: reset phase on rising edge
        if (syncSignal && !lastSync) {
            phase = 0.0f;
        }
        lastSync = syncSignal;
    }
    
    void reset() {
        phase = 0.0f;
        lastSync = false;
    }
    
    float getPhase() const {
        return phase;
    }
    
    uint32_t getPhaseAccumulator() const {
        return static_cast<uint32_t>(phase * 16777216.0f);
    }
    
    float generateSawtooth() {
        float value = (2.0f * phase) - 1.0f;
        value -= polyBlep(phase);
        
        phase += increment;
        if (phase >= 1.0f) phase -= 1.0f;
        
        return value;
    }
    
    float generatePulse(float pulseWidth) {
        // Clamp pulse width to prevent issues
        pulseWidth = std::max(0.01f, std::min(0.99f, pulseWidth));
        
        float value = (phase < pulseWidth) ? 1.0f : -1.0f;
        value += polyBlep(phase);
        value -= polyBlep(std::fmod(phase + (1.0f - pulseWidth), 1.0f));
        
        phase += increment;
        if (phase >= 1.0f) phase -= 1.0f;
        
        return value;
    }
    
    float generateTriangle() {
        // SID-style triangle: use phase accumulator MSB for direction
        uint32_t phaseAcc = static_cast<uint32_t>(phase * 16777216.0f);
        uint32_t msb = phaseAcc & 0x800000;
        uint32_t value = (msb ? ~phaseAcc : phaseAcc) & 0x7FFFFF;
        
        phase += increment;
        if (phase >= 1.0f) phase -= 1.0f;
        
        return (value / 4194303.0f) * 2.0f - 1.0f; // Convert to ±1.0
    }
    
    // Update phase without generating output (for sync source)
    void updatePhase() {
        phase += increment;
        if (phase >= 1.0f) phase -= 1.0f;
    }
    
    // Check if phase crossed zero (for sync detection)
    bool phaseWentHigh() const {
        return phase < increment && increment > 0.0f;
    }
};

} // namespace SIDRack