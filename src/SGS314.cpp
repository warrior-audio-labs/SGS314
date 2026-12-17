#include "plugin.hpp"
#include "SpringReverb.hpp"
#include <cmath>

static inline float clampf(float v, float a, float b) { return v < a ? a : (v > b ? b : v); }
static inline float sanitizef(float v) { return std::isfinite(v) ? v : 0.f; }

struct SGS314 : Module {
	enum ParamId { MIX, DWELL, TONE, BYPASS_PARAM, PARAMS_LEN };
	enum InputId { AUDIO_IN, INPUTS_LEN };
	enum OutputId { WET_OUT, MAIN_OUT, OUTPUTS_LEN };
	enum LightId { LIGHTS_LEN };

	SpringReverb spring;
	float lastSampleRate = 0.f;

	SGS314() {
		config(PARAMS_LEN, INPUTS_LEN, OUTPUTS_LEN, LIGHTS_LEN);
		configParam(MIX, 0.f, 1.f, 0.25f, "Mix", "%", 0.f, 100.f);
		configParam(DWELL, 0.f, 1.f, 0.5f, "Dwell", "%", 0.f, 100.f);
		configParam(TONE, 0.f, 1.f, 0.5f, "Tone", "%", 0.f, 100.f);
		configSwitch(BYPASS_PARAM, 0.f, 1.f, 0.f, "Bypass", {"Off", "On"});
		configInput(AUDIO_IN, "Audio input");
		configOutput(WET_OUT, "Wet output");
		configOutput(MAIN_OUT, "Main output");
		spring.init(48000.f);
		lastSampleRate = 48000.f;
	}

	void onReset(const Module::ResetEvent& e) override {
		Module::onReset(e);
		spring.reset();
	}

	void process(const ProcessArgs& args) override {
		float dt = sanitizef(args.sampleTime);
		if (dt < 0.f)
			dt = 0.f;
		float sr = sanitizef(args.sampleRate);
		if (sr > 0.f && sr != lastSampleRate) {
			spring.init(sr);
			lastSampleRate = sr;
		}
		float in = clampf(sanitizef(inputs[AUDIO_IN].getVoltage()), -10.f, 10.f);
		float dwell = clampf(sanitizef(params[DWELL].getValue()), 0.f, 1.f);
		float tone = clampf(sanitizef(params[TONE].getValue()), 0.f, 1.f);
		float mix = clampf(sanitizef(params[MIX].getValue()), 0.f, 1.f);
		bool bypass = params[BYPASS_PARAM].getValue() > 0.5f;
		if (bypass) {
			// Dry-through: original unaffected signal on main output, no wet effect.
			outputs[WET_OUT].setVoltage(0.f);
			outputs[MAIN_OUT].setVoltage(in);
			return;
		}
		float wet = spring.process(dt, in, dwell, tone);
		outputs[WET_OUT].setVoltage(clampf(wet, -10.f, 10.f));
		outputs[MAIN_OUT].setVoltage(clampf(in + wet * mix, -10.f, 10.f));
	}
};

struct SGS314Widget : ModuleWidget {
	SGS314Widget(SGS314* module) {
		setModule(module);
		setPanel(createPanel(asset::plugin(pluginInstance, "res/SGS314.svg")));

		addChild(createWidget<ScrewSilver>(Vec(RACK_GRID_WIDTH, 0)));
		addChild(createWidget<ScrewSilver>(Vec(box.size.x - 2 * RACK_GRID_WIDTH, 0)));
		addChild(createWidget<ScrewSilver>(Vec(RACK_GRID_WIDTH, RACK_GRID_HEIGHT - RACK_GRID_WIDTH)));
		addChild(createWidget<ScrewSilver>(Vec(box.size.x - 2 * RACK_GRID_WIDTH, RACK_GRID_HEIGHT - RACK_GRID_WIDTH)));

		addInput(createInputCentered<PJ301MPort>(Vec(135.f, 52.f), module, SGS314::AUDIO_IN));
		addParam(createParamCentered<RoundBlackKnob>(Vec(135.f, 112.f), module, SGS314::MIX));
		addParam(createParamCentered<RoundBlackKnob>(Vec(135.f, 172.f), module, SGS314::DWELL));
		addParam(createParamCentered<RoundBlackKnob>(Vec(135.f, 232.f), module, SGS314::TONE));
		addOutput(createOutputCentered<PJ301MPort>(Vec(75.f, 300.f), module, SGS314::MAIN_OUT));
		addOutput(createOutputCentered<PJ301MPort>(Vec(195.f, 300.f), module, SGS314::WET_OUT));
		addParam(createParamCentered<CKSS>(Vec(135.f, 340.f), module, SGS314::BYPASS_PARAM));
	}
};

Model* modelSGS314 = createModel<SGS314, SGS314Widget>("SGS314");
