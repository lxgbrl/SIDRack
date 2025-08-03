#pragma once

#include <cmath>
#include <cstdint>

namespace SIDRack {

// SID Multimode Filter Implementation
// Based on state variable topology for accurate SID sound
class SIDFilter {
public:
    struct FilterOutput {
        float lowpass = 0.0f;
        float highpass = 0.0f;
        float bandpass = 0.0f;
        float mixed = 0.0f;
    };
    
private:
    // Two integrators for state variable topology
    float integrator1 = 0.0f;
    float integrator2 = 0.0f;
    float f = 0.1f;  // Frequency coefficient
    float q = 0.0f;  // Resonance coefficient
    
    // Filter configuration
    uint16_t cutoffFreq = 1024;  // 11-bit cutoff value
    uint8_t resonance = 0;       // 4-bit resonance value
    uint8_t volume = 15;         // 4-bit volume
    
    // Voice filtering flags
    bool filterVoice1 = false;
    bool filterVoice2 = false;
    bool filterVoice3 = false;
    bool filterExternal = false;
    bool disconnectVoice3 = false;
    
    // Filter mode flags
    bool lowpassEnabled = false;
    bool bandpassEnabled = false;
    bool highpassEnabled = false;
    
public:
    SIDFilter() {
        updateCoefficients();
    }
    
    void setCutoff(uint16_t cutoffValue) {
        cutoffFreq = cutoffValue & 0x07FF; // 11-bit value
        updateCoefficients();
    }
    
    void setResonance(uint8_t resValue) {
        resonance = resValue & 0x0F; // 4-bit value
        updateCoefficients();
    }
    
    void setFilterControl(uint8_t filterControl) {
        filterVoice1 = (filterControl & 0x01) != 0;
        filterVoice2 = (filterControl & 0x02) != 0;
        filterVoice3 = (filterControl & 0x04) != 0;
        filterExternal = (filterControl & 0x08) != 0;
    }
    
    void setModeVolume(uint8_t modeVol) {
        volume = modeVol & 0x0F;
        lowpassEnabled = (modeVol & 0x10) != 0;
        bandpassEnabled = (modeVol & 0x20) != 0;
        highpassEnabled = (modeVol & 0x40) != 0;
        disconnectVoice3 = (modeVol & 0x80) != 0;
    }
    
    FilterOutput process(float voice1, float voice2, float voice3, float external = 0.0f) {
        // Mix voices based on filter routing
        float unfilteredMix = 0.0f;
        float filteredInput = 0.0f;
        
        // Voice 1
        if (filterVoice1) {
            filteredInput += voice1;
        } else {
            unfilteredMix += voice1;
        }
        
        // Voice 2
        if (filterVoice2) {
            filteredInput += voice2;
        } else {
            unfilteredMix += voice2;
        }
        
        // Voice 3 (can be disconnected)
        if (!disconnectVoice3) {
            if (filterVoice3) {
                filteredInput += voice3;
            } else {
                unfilteredMix += voice3;
            }
        }
        
        // External input
        if (filterExternal) {
            filteredInput += external;
        } else {
            unfilteredMix += external;
        }
        
        // Process through state variable filter
        FilterOutput result = processStateVariable(filteredInput);
        
        // Select output mode
        float filteredOutput = 0.0f;
        if (lowpassEnabled) filteredOutput += result.lowpass;
        if (bandpassEnabled) filteredOutput += result.bandpass;
        if (highpassEnabled) filteredOutput += result.highpass;
        
        // Mix filtered and unfiltered signals
        result.mixed = (unfilteredMix + filteredOutput) * (volume / 15.0f);
        
        return result;
    }
    
private:
    void updateCoefficients() {
        // Convert SID cutoff to filter frequency
        // SID cutoff range: approximately 30Hz to 12kHz
        float cutoffHz = 30.0f + (cutoffFreq / 2047.0f) * (12000.0f - 30.0f);
        
        // Calculate frequency coefficient for state variable filter
        f = 2.0f * std::sin(M_PI * cutoffHz / 44100.0f);
        
        // Limit f to prevent instability
        if (f > 1.0f) f = 1.0f;
        
        // Convert resonance to Q factor
        // SID resonance is highly nonlinear
        float resFloat = resonance / 15.0f;
        q = resFloat * resFloat * 15.0f; // Approximate nonlinear curve
        if (q > 15.0f) q = 15.0f;
    }
    
    FilterOutput processStateVariable(float input) {
        FilterOutput result;
        
        // State variable filter equations
        result.lowpass = integrator2;
        result.bandpass = integrator1;
        result.highpass = input - result.lowpass - (q * result.bandpass);
        
        // Update integrators
        integrator1 += f * result.highpass;
        integrator2 += f * result.bandpass;
        
        // Apply some limiting to prevent runaway
        if (integrator1 > 10.0f) integrator1 = 10.0f;
        if (integrator1 < -10.0f) integrator1 = -10.0f;
        if (integrator2 > 10.0f) integrator2 = 10.0f;
        if (integrator2 < -10.0f) integrator2 = -10.0f;
        
        return result;
    }
    
public:
    // VCV Rack integration helpers
    void setCutoffFromCV(float cv) {
        // Convert ±5V to cutoff range
        float normalizedCV = (cv + 5.0f) / 10.0f; // Convert to 0-1
        normalizedCV = std::max(0.0f, std::min(1.0f, normalizedCV));
        setCutoff(static_cast<uint16_t>(normalizedCV * 2047.0f));
    }
    
    void setResonanceFromCV(float cv) {
        // Convert ±5V to resonance range
        float normalizedCV = (cv + 5.0f) / 10.0f; // Convert to 0-1
        normalizedCV = std::max(0.0f, std::min(1.0f, normalizedCV));
        setResonance(static_cast<uint8_t>(normalizedCV * 15.0f));
    }
    
    // Getters for UI feedback
    uint16_t getCutoff() const { return cutoffFreq; }
    uint8_t getResonance() const { return resonance; }
    uint8_t getVolume() const { return volume; }
    
    bool isVoice1Filtered() const { return filterVoice1; }
    bool isVoice2Filtered() const { return filterVoice2; }
    bool isVoice3Filtered() const { return filterVoice3; }
    bool isExternalFiltered() const { return filterExternal; }
    bool isVoice3Disconnected() const { return disconnectVoice3; }
    
    bool isLowpassEnabled() const { return lowpassEnabled; }
    bool isBandpassEnabled() const { return bandpassEnabled; }
    bool isHighpassEnabled() const { return highpassEnabled; }
    
    // Reset filter state
    void reset() {
        integrator1 = 0.0f;
        integrator2 = 0.0f;
        cutoffFreq = 1024;
        resonance = 0;
        volume = 15;
        
        filterVoice1 = false;
        filterVoice2 = false;
        filterVoice3 = false;
        filterExternal = false;
        disconnectVoice3 = false;
        
        lowpassEnabled = false;
        bandpassEnabled = false;
        highpassEnabled = false;
        
        updateCoefficients();
    }
};

} // namespace SIDRack