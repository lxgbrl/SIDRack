#include <rack.hpp>
#include "SIDVoice.hpp"
#include "SIDFilter.hpp"
#include "SIDChip.hpp"

using namespace rack;
using namespace SIDRack;

extern Plugin* pluginInstance;

struct SIDModule : Module {
    enum ParamIds {
        // Voice 1 parameters
        VOICE1_FREQ_PARAM, VOICE1_PW_PARAM,
        VOICE1_ATTACK_PARAM, VOICE1_DECAY_PARAM, VOICE1_SUSTAIN_PARAM, VOICE1_RELEASE_PARAM,
        VOICE1_WAVEFORM_PARAM, // 4-bit switch for waveforms
        
        // Voice 2 parameters
        VOICE2_FREQ_PARAM, VOICE2_PW_PARAM,
        VOICE2_ATTACK_PARAM, VOICE2_DECAY_PARAM, VOICE2_SUSTAIN_PARAM, VOICE2_RELEASE_PARAM,
        VOICE2_WAVEFORM_PARAM,
        
        // Voice 3 parameters
        VOICE3_FREQ_PARAM, VOICE3_PW_PARAM,
        VOICE3_ATTACK_PARAM, VOICE3_DECAY_PARAM, VOICE3_SUSTAIN_PARAM, VOICE3_RELEASE_PARAM,
        VOICE3_WAVEFORM_PARAM,
        
        // Filter parameters
        FILTER_CUTOFF_PARAM, FILTER_RESONANCE_PARAM,
        FILTER_MODE_PARAM, // LP/BP/HP switches
        FILTER_ROUTING_PARAM, // Which voices go through filter
        
        // Global parameters
        MASTER_VOLUME_PARAM,
        RING_MOD_PARAM, // Ring modulation enable
        HARD_SYNC_PARAM, // Hard sync enable
        
        NUM_PARAMS
    };
    
    enum InputIds {
        // Voice 1 inputs
        VOICE1_PITCH_INPUT, VOICE1_GATE_INPUT, VOICE1_PW_INPUT,
        
        // Voice 2 inputs  
        VOICE2_PITCH_INPUT, VOICE2_GATE_INPUT, VOICE2_PW_INPUT,
        
        // Voice 3 inputs
        VOICE3_PITCH_INPUT, VOICE3_GATE_INPUT, VOICE3_PW_INPUT,
        
        // Filter inputs
        FILTER_CUTOFF_INPUT, FILTER_RESONANCE_INPUT,
        
        // External audio input
        EXTERNAL_AUDIO_INPUT,
        
        NUM_INPUTS
    };
    
    enum OutputIds {
        // Individual voice outputs
        VOICE1_OUTPUT, VOICE2_OUTPUT, VOICE3_OUTPUT,
        
        // Mixed and filtered outputs
        MIXED_OUTPUT, FILTERED_OUTPUT,
        
        NUM_OUTPUTS
    };
    
    enum LightIds {
        // Voice gate LEDs
        VOICE1_GATE_LIGHT, VOICE2_GATE_LIGHT, VOICE3_GATE_LIGHT,
        
        // Filter mode LEDs
        FILTER_LP_LIGHT, FILTER_BP_LIGHT, FILTER_HP_LIGHT,
        
        NUM_LIGHTS
    };
    
    // Core SID components
    SIDVoice voices[3];
    SIDFilter filter;
    
    // Performance optimization
    dsp::ClockDivider processDivider;
    
    SIDModule() {
        config(NUM_PARAMS, NUM_INPUTS, NUM_OUTPUTS, NUM_LIGHTS);
        
        // Configure voice parameters
        for (int v = 0; v < 3; v++) {
            configParam(VOICE1_FREQ_PARAM + v * 7, -5.f, 5.f, 0.f, 
                       string::f("Voice %d Frequency", v + 1), " Hz", 2, dsp::FREQ_C4);
            configParam(VOICE1_PW_PARAM + v * 7, 0.f, 1.f, 0.5f,
                       string::f("Voice %d Pulse Width", v + 1), "%", 0, 100);
            configParam(VOICE1_ATTACK_PARAM + v * 7, 0.f, 15.f, 0.f,
                       string::f("Voice %d Attack", v + 1));
            configParam(VOICE1_DECAY_PARAM + v * 7, 0.f, 15.f, 0.f,
                       string::f("Voice %d Decay", v + 1));
            configParam(VOICE1_SUSTAIN_PARAM + v * 7, 0.f, 15.f, 15.f,
                       string::f("Voice %d Sustain", v + 1));
            configParam(VOICE1_RELEASE_PARAM + v * 7, 0.f, 15.f, 0.f,
                       string::f("Voice %d Release", v + 1));
            configParam(VOICE1_WAVEFORM_PARAM + v * 7, 0.f, 15.f, 2.f, // Default sawtooth
                       string::f("Voice %d Waveform", v + 1));
        }
        
        // Configure filter parameters
        configParam(FILTER_CUTOFF_PARAM, 0.f, 1.f, 0.5f, "Filter Cutoff");
        configParam(FILTER_RESONANCE_PARAM, 0.f, 1.f, 0.f, "Filter Resonance");
        configParam(FILTER_MODE_PARAM, 0.f, 7.f, 1.f, "Filter Mode"); // LP=1, BP=2, HP=4
        configParam(FILTER_ROUTING_PARAM, 0.f, 15.f, 0.f, "Filter Routing");
        
        // Configure global parameters
        configParam(MASTER_VOLUME_PARAM, 0.f, 1.f, 0.8f, "Master Volume");
        configParam(RING_MOD_PARAM, 0.f, 1.f, 0.f, "Ring Modulation");
        configParam(HARD_SYNC_PARAM, 0.f, 1.f, 0.f, "Hard Sync");
        
        // Configure inputs
        for (int v = 0; v < 3; v++) {
            configInput(VOICE1_PITCH_INPUT + v * 3, string::f("Voice %d Pitch", v + 1));
            configInput(VOICE1_GATE_INPUT + v * 3, string::f("Voice %d Gate", v + 1));
            configInput(VOICE1_PW_INPUT + v * 3, string::f("Voice %d Pulse Width", v + 1));
        }
        
        configInput(FILTER_CUTOFF_INPUT, "Filter Cutoff");
        configInput(FILTER_RESONANCE_INPUT, "Filter Resonance");
        configInput(EXTERNAL_AUDIO_INPUT, "External Audio");
        
        // Configure outputs
        for (int v = 0; v < 3; v++) {
            configOutput(VOICE1_OUTPUT + v, string::f("Voice %d", v + 1));
        }
        configOutput(MIXED_OUTPUT, "Mixed");
        configOutput(FILTERED_OUTPUT, "Filtered");
        
        // Setup voice interconnections for ring mod and sync
        voices[0].setRingModSource(&voices[2]); // Voice 1 ← Voice 3
        voices[1].setRingModSource(&voices[0]); // Voice 2 ← Voice 1
        voices[2].setRingModSource(&voices[1]); // Voice 3 ← Voice 2
        
        voices[0].setSyncSource(&voices[2]);    // Voice 1 ← Voice 3
        voices[1].setSyncSource(&voices[0]);    // Voice 2 ← Voice 1
        voices[2].setSyncSource(&voices[1]);    // Voice 3 ← Voice 2
        
        // Performance optimization - update some params at lower rate
        processDivider.setDivision(16);
    }
    
    void process(const ProcessArgs& args) override {
        // Update filter parameters at divided rate for efficiency
        if (processDivider.process()) {
            updateFilterParameters();
        }
        
        float voiceOutputs[3] = {0.f, 0.f, 0.f};
        
        // Process each voice
        for (int v = 0; v < 3; v++) {
            processVoice(v, args.sampleRate);
            voiceOutputs[v] = voices[v].process(args.sampleRate);
            
            // Set individual voice output
            outputs[VOICE1_OUTPUT + v].setVoltage(voiceOutputs[v] * 5.f);
            
            // Update gate LED
            lights[VOICE1_GATE_LIGHT + v].setBrightness(voices[v].isGated() ? 1.f : 0.f);
        }
        
        // External audio input
        float externalInput = inputs[EXTERNAL_AUDIO_INPUT].getVoltage() / 5.f;
        
        // Process through filter
        auto filterResult = filter.process(voiceOutputs[0], voiceOutputs[1], voiceOutputs[2], externalInput);
        
        // Set mixed output (unfiltered mix)
        float mixedOutput = (voiceOutputs[0] + voiceOutputs[1] + voiceOutputs[2] + externalInput) * 
                           params[MASTER_VOLUME_PARAM].getValue();
        outputs[MIXED_OUTPUT].setVoltage(mixedOutput * 5.f);
        
        // Set filtered output
        outputs[FILTERED_OUTPUT].setVoltage(filterResult.mixed * 5.f);
        
        // Update filter mode LEDs
        lights[FILTER_LP_LIGHT].setBrightness(filter.isLowpassEnabled() ? 1.f : 0.f);
        lights[FILTER_BP_LIGHT].setBrightness(filter.isBandpassEnabled() ? 1.f : 0.f);
        lights[FILTER_HP_LIGHT].setBrightness(filter.isHighpassEnabled() ? 1.f : 0.f);
    }
    
private:
    void processVoice(int voiceIndex, float sampleRate) {
        // Calculate pitch
        float pitch = params[VOICE1_FREQ_PARAM + voiceIndex * 7].getValue();
        pitch += inputs[VOICE1_PITCH_INPUT + voiceIndex * 3].getVoltage();
        
        // Set frequency from pitch
        voices[voiceIndex].setFrequencyFromPitch(pitch, sampleRate);
        
        // Handle gate
        bool gate = inputs[VOICE1_GATE_INPUT + voiceIndex * 3].getVoltage() > 2.f;
        voices[voiceIndex].setGate(gate);
        
        // Set pulse width
        float pwParam = params[VOICE1_PW_PARAM + voiceIndex * 7].getValue();
        float pwCV = inputs[VOICE1_PW_INPUT + voiceIndex * 3].getVoltage() / 10.f; // ±5V to ±0.5
        float pulseWidth = clamp(pwParam + pwCV, 0.f, 1.f);
        voices[voiceIndex].setPulseWidth(static_cast<uint16_t>(pulseWidth * 4095.f));
        
        // Set ADSR parameters
        uint8_t attack = static_cast<uint8_t>(params[VOICE1_ATTACK_PARAM + voiceIndex * 7].getValue());
        uint8_t decay = static_cast<uint8_t>(params[VOICE1_DECAY_PARAM + voiceIndex * 7].getValue());
        uint8_t sustain = static_cast<uint8_t>(params[VOICE1_SUSTAIN_PARAM + voiceIndex * 7].getValue());
        uint8_t release = static_cast<uint8_t>(params[VOICE1_RELEASE_PARAM + voiceIndex * 7].getValue());
        
        voices[voiceIndex].setAttackDecay((attack << 4) | decay);
        voices[voiceIndex].setSustainRelease((sustain << 4) | release);
        
        // Set waveform
        uint8_t waveform = static_cast<uint8_t>(params[VOICE1_WAVEFORM_PARAM + voiceIndex * 7].getValue());
        uint8_t control = 0;
        
        // Map waveform parameter to control bits
        if (waveform & 1) control |= TRIANGLE;
        if (waveform & 2) control |= SAWTOOTH;
        if (waveform & 4) control |= PULSE;
        if (waveform & 8) control |= NOISE;
        
        // Add ring modulation and hard sync if enabled
        bool ringMod = params[RING_MOD_PARAM].getValue() > 0.5f;
        bool hardSync = params[HARD_SYNC_PARAM].getValue() > 0.5f;
        
        if (ringMod) control |= RING;
        if (hardSync) control |= SYNC;
        
        // Preserve gate state when setting control
        if (voices[voiceIndex].isGated()) control |= GATE;
        
        voices[voiceIndex].setControl(control);
    }
    
    void updateFilterParameters() {
        // Update filter cutoff
        float cutoff = params[FILTER_CUTOFF_PARAM].getValue();
        cutoff += inputs[FILTER_CUTOFF_INPUT].getVoltage() / 10.f; // ±5V to ±0.5
        cutoff = clamp(cutoff, 0.f, 1.f);
        filter.setCutoff(static_cast<uint16_t>(cutoff * 2047.f));
        
        // Update filter resonance
        float resonance = params[FILTER_RESONANCE_PARAM].getValue();
        resonance += inputs[FILTER_RESONANCE_INPUT].getVoltage() / 10.f;
        resonance = clamp(resonance, 0.f, 1.f);
        filter.setResonance(static_cast<uint8_t>(resonance * 15.f));
        
        // Update filter mode
        uint8_t filterMode = static_cast<uint8_t>(params[FILTER_MODE_PARAM].getValue());
        uint8_t modeVol = (filter.getVolume() & 0x0F); // Preserve volume
        
        if (filterMode & 1) modeVol |= LP; // Low pass
        if (filterMode & 2) modeVol |= BP; // Band pass
        if (filterMode & 4) modeVol |= HP; // High pass
        
        filter.setModeVolume(modeVol);
        
        // Update filter routing
        uint8_t routing = static_cast<uint8_t>(params[FILTER_ROUTING_PARAM].getValue());
        filter.setFilterControl(routing);
    }
};

struct SIDModuleWidget : ModuleWidget {
    SIDModuleWidget(SIDModule* module) {
        setModule(module);
        setPanel(createPanel(asset::plugin(pluginInstance, "res/SIDModule.svg")));
        
        addChild(createWidget<ScrewSilver>(Vec(RACK_GRID_WIDTH, 0)));
        addChild(createWidget<ScrewSilver>(Vec(box.size.x - 2 * RACK_GRID_WIDTH, 0)));
        addChild(createWidget<ScrewSilver>(Vec(RACK_GRID_WIDTH, RACK_GRID_HEIGHT - RACK_GRID_WIDTH)));
        addChild(createWidget<ScrewSilver>(Vec(box.size.x - 2 * RACK_GRID_WIDTH, RACK_GRID_HEIGHT - RACK_GRID_WIDTH)));
        
        // Voice controls - arranged in 3 columns
        for (int v = 0; v < 3; v++) {
            float xPos = 14.2f + v * 27.0f; // Voice columns at 12.7, 32.7, 52.7mm
            
            // Voice frequency knob
            addParam(createParamCentered<Davies1900hBlackKnob>(
                mm2px(Vec(xPos, 21.5)), module, SIDModule::VOICE1_FREQ_PARAM + v * 7));
            
            // Pulse width knob
            addParam(createParamCentered<Trimpot>(
                mm2px(Vec(xPos, 38.5)), module, SIDModule::VOICE1_PW_PARAM + v * 7));
            
            // ADSR knobs (smaller, in a 2x2 grid)
            addParam(createParamCentered<RoundSmallBlackKnob>(
                mm2px(Vec(xPos - 4.5, 52)), module, SIDModule::VOICE1_ATTACK_PARAM + v * 7));
            addParam(createParamCentered<RoundSmallBlackKnob>(
                mm2px(Vec(xPos + 4, 52)), module, SIDModule::VOICE1_DECAY_PARAM + v * 7));
            addParam(createParamCentered<RoundSmallBlackKnob>(
                mm2px(Vec(xPos - 4.5, 62)), module, SIDModule::VOICE1_SUSTAIN_PARAM + v * 7));
            addParam(createParamCentered<RoundSmallBlackKnob>(
                mm2px(Vec(xPos + 4, 62)), module, SIDModule::VOICE1_RELEASE_PARAM + v * 7));
            
            // Waveform switch (4-position for Triangle/Saw/Pulse/Noise)
            addParam(createParamCentered<CKSSThree>(
                mm2px(Vec(xPos + 13.5, 53)), module, SIDModule::VOICE1_WAVEFORM_PARAM + v * 7));
            
            // CV Inputs
            addInput(createInputCentered<PJ301MPort>(
                mm2px(Vec(xPos - 8.5, 76)), module, SIDModule::VOICE1_PITCH_INPUT + v * 3));
            addInput(createInputCentered<PJ301MPort>(
                mm2px(Vec(xPos, 76)), module, SIDModule::VOICE1_GATE_INPUT + v * 3));
            addInput(createInputCentered<PJ301MPort>(
                mm2px(Vec(xPos + 8.5, 76)), module, SIDModule::VOICE1_PW_INPUT + v * 3));
            
            // Voice output
            addOutput(createOutputCentered<PJ301MPort>(
                mm2px(Vec(xPos, 89)), module, SIDModule::VOICE1_OUTPUT + v));
            
            // Gate LED
            addChild(createLightCentered<MediumLight<RedLight>>(
                mm2px(Vec(xPos - 8, 89)), module, SIDModule::VOICE1_GATE_LIGHT + v));
        }
        
        // Filter section (bottom area)
        float filterY = 104.0f;
        
        // Filter cutoff and resonance
        addParam(createParamCentered<Davies1900hWhiteKnob>(
            mm2px(Vec(26, filterY + 4)), module, SIDModule::FILTER_CUTOFF_PARAM));
        addParam(createParamCentered<Davies1900hBlackKnob>(
            mm2px(Vec(48, filterY + 4)), module, SIDModule::FILTER_RESONANCE_PARAM));
        
        // Filter mode switches (LP/BP/HP)
        addParam(createParamCentered<CKSS>(
            mm2px(Vec(64.5, filterY + 5)), module, SIDModule::FILTER_MODE_PARAM));
        
        // Filter routing switch
        addParam(createParamCentered<CKSSThree>(
            mm2px(Vec(71, filterY + 5)), module, SIDModule::FILTER_ROUTING_PARAM));
        
        // Filter CV inputs
        addInput(createInputCentered<PJ301MPort>(
            mm2px(Vec(14.5, filterY + 11)), module, SIDModule::FILTER_CUTOFF_INPUT));
        addInput(createInputCentered<PJ301MPort>(
            mm2px(Vec(36.5, filterY + 11)), module, SIDModule::FILTER_RESONANCE_INPUT));
        
        // Filter mode LEDs
        addChild(createLightCentered<SmallLight<GreenLight>>(
            mm2px(Vec(64, filterY + 12.5)), module, SIDModule::FILTER_LP_LIGHT));
        addChild(createLightCentered<SmallLight<YellowLight>>(
            mm2px(Vec(68, filterY + 12.5)), module, SIDModule::FILTER_BP_LIGHT));
        addChild(createLightCentered<SmallLight<RedLight>>(
            mm2px(Vec(72, filterY + 12.5)), module, SIDModule::FILTER_HP_LIGHT));
        
        // Global controls and outputs (right side)
        float rightX = 95.0f;
        
        // Master volume
        addParam(createParamCentered<Davies1900hRedKnob>(
            mm2px(Vec(rightX, 21.5)), module, SIDModule::MASTER_VOLUME_PARAM));
        
        // Ring mod and sync switches
        addParam(createParamCentered<CKSS>(
            mm2px(Vec(rightX - 5, 40)), module, SIDModule::RING_MOD_PARAM));
        addParam(createParamCentered<CKSS>(
            mm2px(Vec(rightX + 5, 40)), module, SIDModule::HARD_SYNC_PARAM));
        
        // External audio input
        addInput(createInputCentered<PJ301MPort>(
            mm2px(Vec(rightX, 76)), module, SIDModule::EXTERNAL_AUDIO_INPUT));
        
        // Main outputs
        addOutput(createOutputCentered<PJ301MPort>(
            mm2px(Vec(rightX - 4.5, 89)), module, SIDModule::MIXED_OUTPUT));
        addOutput(createOutputCentered<PJ301MPort>(
            mm2px(Vec(rightX + 4.5, 89)), module, SIDModule::FILTERED_OUTPUT));
    }
};

Model* modelSIDModule = createModel<SIDModule, SIDModuleWidget>("SIDModule");