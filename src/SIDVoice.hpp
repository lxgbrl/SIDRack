#pragma once

#include "SIDChip.hpp"
#include <cstdint>
#include <cmath>

namespace SIDRack {

// ADSR Envelope Generator with SID-accurate timing
class ADSREnvelope {
public:
    enum State { IDLE, ATTACK, DECAY, SUSTAIN, RELEASE };
    
private:
    State currentState = IDLE;
    float currentLevel = 0.0f;
    float targetLevel = 0.0f;
    float rate = 0.0f;
    uint8_t sustainLevel = 0;
    bool gateOn = false;
    
    // SID timing rates (approximated for 44.1kHz sample rate)
    static constexpr float ATTACK_RATES[16] = {
        0.0002f, 0.0008f, 0.0016f, 0.0024f, 0.0038f, 0.0056f, 0.0068f, 0.0080f,
        0.0100f, 0.0250f, 0.0500f, 0.0800f, 0.1000f, 0.3000f, 0.5000f, 0.8000f
    };
    
    static constexpr float DECAY_RELEASE_RATES[16] = {
        0.00006f, 0.00024f, 0.00048f, 0.00072f, 0.00114f, 0.00168f, 0.00204f, 0.00240f,
        0.00300f, 0.00750f, 0.01500f, 0.02400f, 0.03000f, 0.09000f, 0.15000f, 0.24000f
    };
    
    uint8_t attackRate = 0;
    uint8_t decayRate = 0;
    uint8_t releaseRate = 0;
    
public:
    void setAttackDecay(uint8_t ad) {
        attackRate = (ad >> 4) & 0x0F;
        decayRate = ad & 0x0F;
    }
    
    void setSustainRelease(uint8_t sr) {
        sustainLevel = (sr >> 4) & 0x0F;
        releaseRate = sr & 0x0F;
    }
    
    void gate(bool on) {
        if (on && !gateOn) {
            gateOn = true;
            currentState = ATTACK;
            targetLevel = 1.0f;
            rate = ATTACK_RATES[attackRate];
        } else if (!on && gateOn) {
            gateOn = false;
            currentState = RELEASE;
            targetLevel = 0.0f;
            rate = DECAY_RELEASE_RATES[releaseRate];
        }
    }
    
    float process() {
        switch (currentState) {
            case IDLE:
                return 0.0f;
                
            case ATTACK:
                currentLevel += rate;
                if (currentLevel >= targetLevel) {
                    currentLevel = targetLevel;
                    currentState = DECAY;
                    targetLevel = sustainLevel / 15.0f;
                    rate = DECAY_RELEASE_RATES[decayRate];
                }
                break;
                
            case DECAY:
                if (currentLevel > targetLevel) {
                    currentLevel -= rate;
                    if (currentLevel <= targetLevel) {
                        currentLevel = targetLevel;
                        currentState = SUSTAIN;
                        rate = 0.0f;
                    }
                } else {
                    currentState = SUSTAIN;
                }
                break;
                
            case SUSTAIN:
                currentLevel = sustainLevel / 15.0f;
                break;
                
            case RELEASE:
                currentLevel -= rate;
                if (currentLevel <= 0.0f) {
                    currentLevel = 0.0f;
                    currentState = IDLE;
                }
                break;
        }
        
        return std::max(0.0f, std::min(1.0f, currentLevel));
    }
    
    State getState() const { return currentState; }
    float getLevel() const { return currentLevel; }
};

// Individual SID Voice Implementation
class SIDVoice {
private:
    // Core oscillator and noise generator
    AntiAliasedOscillator oscillator;
    SIDNoise noiseGenerator;
    ADSREnvelope envelope;
    
    // Voice state matching SID registers
    uint16_t frequency = 0;          // $D400-$D401 equivalent
    uint16_t pulseWidth = 0x800;     // $D402-$D403 (12-bit, 50% default)
    uint8_t control = 0;             // $D404 (waveform + modulation flags)
    uint8_t attackDecay = 0;         // $D405 (4 bits each)
    uint8_t sustainRelease = 0;      // $D406 (4 bits each)
    
    // Modulation sources (ring mod and sync)
    SIDVoice* ringModSource = nullptr;
    SIDVoice* syncSource = nullptr;
    
    // Output for ring modulation
    float lastOutput = 0.0f;
    uint32_t lastPhaseAccumulator = 0;
    
public:
    SIDVoice() {
        envelope.setAttackDecay(0x00);
        envelope.setSustainRelease(0x00);
    }
    
    // Register interface
    void setFrequency(uint16_t freq) {
        frequency = freq;
        float actualFreq = SIDClock::frequencyToIncrement(freq, 44100.0f) * 44100.0f;
        oscillator.setFrequency(actualFreq, 44100.0f);
    }
    
    void setPulseWidth(uint16_t pw) {
        pulseWidth = pw & 0x0FFF; // 12-bit value
    }
    
    void setControl(uint8_t ctrl) {
        bool wasGated = control & GATE;
        control = ctrl;
        bool isGated = control & GATE;
        
        // Handle gate changes
        if (isGated != wasGated) {
            envelope.gate(isGated);
        }
        
        // Handle test bit
        if (control & TEST) {
            oscillator.reset();
            noiseGenerator.setTest(true);
        } else {
            noiseGenerator.setTest(false);
        }
    }
    
    void setAttackDecay(uint8_t ad) {
        attackDecay = ad;
        envelope.setAttackDecay(ad);
    }
    
    void setSustainRelease(uint8_t sr) {
        sustainRelease = sr;
        envelope.setSustainRelease(sr);
    }
    
    // Modulation setup
    void setRingModSource(SIDVoice* source) {
        ringModSource = source;
    }
    
    void setSyncSource(SIDVoice* source) {
        syncSource = source;
    }
    
    // Waveform generation
    float generateTriangle() {
        float output = oscillator.generateTriangle();
        
        // Ring modulation: multiply with ring mod source triangle
        if ((control & RING) && ringModSource) {
            // Get ring mod source MSB
            uint32_t ringPhase = ringModSource->getPhaseAccumulator();
            if (ringPhase & 0x800000) { // MSB set
                output = -output;
            }
        }
        
        return output;
    }
    
    float generateSawtooth() {
        return oscillator.generateSawtooth();
    }
    
    float generatePulse() {
        float pw = pulseWidth / 4095.0f; // Convert 12-bit to 0.0-1.0
        return oscillator.generatePulse(pw);
    }
    
    float generateNoise() {
        return noiseGenerator.generate();
    }
    
    // Main process function
    float process(float sampleRate) {
        // Update oscillator frequency if needed
        if (frequency != 0) {
            float actualFreq = SIDClock::frequencyToIncrement(frequency, sampleRate) * sampleRate;
            oscillator.setFrequency(actualFreq, sampleRate);
        }
        
        // Handle hard sync
        if ((control & SYNC) && syncSource) {
            bool syncSignal = syncSource->oscillator.phaseWentHigh();
            oscillator.sync(syncSignal);
        }
        
        // Generate waveform based on control register
        float output = 0.0f;
        int waveformCount = 0;
        
        if (control & TRIANGLE) {
            output += generateTriangle();
            waveformCount++;
        }
        if (control & SAWTOOTH) {
            output += generateSawtooth();
            waveformCount++;
        }
        if (control & PULSE) {
            output += generatePulse();
            waveformCount++;
        }
        if (control & NOISE) {
            output += generateNoise();
            waveformCount++;
        }
        
        // Average if multiple waveforms are selected
        if (waveformCount > 1) {
            output /= waveformCount;
        }
        
        // Apply envelope
        float envelopeLevel = envelope.process();
        output *= envelopeLevel;
        
        // Store for ring modulation
        lastOutput = output;
        lastPhaseAccumulator = oscillator.getPhaseAccumulator();
        
        return output;
    }
    
    // Accessors for modulation
    uint32_t getPhaseAccumulator() const {
        return oscillator.getPhaseAccumulator();
    }
    
    float getLastOutput() const {
        return lastOutput;
    }
    
    uint8_t getControl() const {
        return control;
    }
    
    // VCV Rack integration helpers
    void setFrequencyFromPitch(float pitch, float sampleRate) {
        uint16_t sidFreq = SIDClock::pitchToSIDFreq(pitch);
        setFrequency(sidFreq);
    }
    
    void setGate(bool gate) {
        if (gate) {
            setControl(control | GATE);
        } else {
            setControl(control & ~GATE);
        }
    }
    
    bool isGated() const {
        return (control & GATE) != 0;
    }
    
    ADSREnvelope::State getEnvelopeState() const {
        return envelope.getState();
    }
    
    float getEnvelopeLevel() const {
        return envelope.getLevel();
    }
    
    // Reset voice
    void reset() {
        oscillator.reset();
        noiseGenerator.reset();
        envelope = ADSREnvelope();
        frequency = 0;
        pulseWidth = 0x800;
        control = 0;
        attackDecay = 0;
        sustainRelease = 0;
        lastOutput = 0.0f;
        lastPhaseAccumulator = 0;
    }
};

} // namespace SIDRack