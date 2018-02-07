#include "XFXWave.hpp"
#include "types.h"
#include "simd.h"
#include "circular.h"
#include "oversample.h"
#include "vcf.h"

#define NUM_MOD_MODES 26

struct SettingsData {
	int mod1_mode;
	int mod2_mode;
	int mod3_mode;
};

struct XFXWaveModule : Module {
	enum ParamIds {
		POSITION_PARAM,
		NOISE_PARAM,
		DENSITY_PARAM,
		SPREAD_PARAM,
		OCTAVE_PARAM,
		SEMI_PARAM,
		FINE_PARAM,
		LEVEL_PARAM,
		MOD1_TYPE_PARAM,
		MOD2_TYPE_PARAM,
		MOD3_TYPE_PARAM,
		MOD1_AMOUNT_PARAM,
		MOD2_AMOUNT_PARAM,
		MOD3_AMOUNT_PARAM,
		MOD1_POST_PARAM,
		MOD2_POST_PARAM,
		MOD3_POST_PARAM,
		BROWSE_BUTTON_PARAM,
		NUM_PARAMS
	};
	enum InputIds {
		POSITION_INPUT,
		NOISE_INPUT,
		MOD1_AMOUNT_INPUT,
		MOD2_AMOUNT_INPUT,
		MOD3_AMOUNT_INPUT,
		FREQUENCY_INPUT,
		FM_INPUT,
		NUM_INPUTS
	};
	enum OutputIds {
		OUT1_OUTPUT,
		OUT2_OUTPUT,
		NUM_OUTPUTS
	};
	enum LightIds {
		NUM_LIGHTS
	};

	float Wave_frequency_with_mod_prev;
	float Wave_frequency_with_mod_value;

	vcf_t *vcf;
	vcf_t *vcf_prev;

	float cross_fade_counter;
	float cross_fade_increment;
	bool cross_fade;

	SettingsData settings;

	XFXWaveModule() : Module(NUM_PARAMS, NUM_INPUTS, NUM_OUTPUTS, NUM_LIGHTS) {
		settings.mod1_mode = 0;
		settings.mod2_mode = 0;
		settings.mod3_mode = 0;

		Wave_frequency_with_mod_prev = -1.0;
		Wave_frequency_with_mod_value = 2000;

		vcf = new vcf_t();
		vcf_prev = new vcf_t();

		cross_fade_counter = 0;
		cross_fade_increment = 800;
		cross_fade = false;
	}

	~XFXWaveModule() {
		delete vcf;
		delete vcf_prev;
	}

	json_t *toJson() override {
		json_t *rootJ = json_object();
		json_t *mod1_modeJ = json_integer(settings.mod1_mode);
		json_object_set_new(rootJ, "mod1_mode", mod1_modeJ);
		json_t *mod2_modeJ = json_integer(settings.mod2_mode);
		json_object_set_new(rootJ, "mod2_mode", mod2_modeJ);
		json_t *mod3_modeJ = json_integer(settings.mod3_mode);
		json_object_set_new(rootJ, "mod3_mode", mod3_modeJ);
		return rootJ;
	}

	void fromJson(json_t *rootJ) override {
		json_t *mod1_modeJ = json_object_get(rootJ, "mod1_mode");
		if (mod1_modeJ) {
			settings.mod1_mode = json_integer_value(mod1_modeJ);
		}
		json_t *mod2_modeJ = json_object_get(rootJ, "mod2_mode");
		if (mod2_modeJ) {
			settings.mod2_mode = json_integer_value(mod2_modeJ);
		}
		json_t *mod3_modeJ = json_object_get(rootJ, "mod3_mode");
		if (mod3_modeJ) {
			settings.mod3_mode = json_integer_value(mod3_modeJ);
		}
	}

	void randomize() override {
		settings.mod1_mode = rand() % NUM_MOD_MODES;
		settings.mod2_mode = rand() % NUM_MOD_MODES;
		settings.mod3_mode = rand() % NUM_MOD_MODES;
	}

	void reset() override {
		settings.mod1_mode = 0;
		settings.mod2_mode = 0;
		settings.mod3_mode = 0;
	}
	
	void step() override;
};


void XFXWaveModule::step() {
	/*
	int system_sample_rate = engineGetSampleRate();

	mode_with_mod = settings.mode;
	mode_with_mod += (int)(0.1*(NUM_MODES-1)*inputs[MODE_INPUT].value + 0.5f);
	if (mode_with_mod < 0) {
		mode_with_mod = 0;
	}
	else if (mode_with_mod > NUM_MODES-1) {
		mode_with_mod = NUM_MODES-1;
	}

	if (mode_with_mod != mode_with_mod_prev) {
		mode_with_mod_prev_cf = mode_with_mod_prev;
		vcf_t *swap = vcf_prev;
		vcf_prev = vcf;
		vcf = swap;
		// Start cross fade
		cross_fade = true;
		cross_fade_counter = 0.0;
		mode_with_mod_prev = mode_with_mod;
	}

	float Wave_frequency_with_mod = params[FREQUENCY_PARAM].value;
	Wave_frequency_with_mod += 0.1*(-1.0f + 2.0f*params[FREQUENCY_TRIM_PARAM].value)*inputs[FREQUENCY_INPUT].value;
	Wave_frequency_with_mod = clampf(Wave_frequency_with_mod, 0.0, 1.0);
	if (Wave_frequency_with_mod != Wave_frequency_with_mod_prev) {
    	Wave_frequency_with_mod_value = 2*powf(10, 1 + 3*Wave_frequency_with_mod);
        Wave_frequency_with_mod_prev = Wave_frequency_with_mod;
    }

	float Wave_resonance_with_mod = params[RESONANCE_PARAM].value;
	Wave_resonance_with_mod += 0.1*(-1.0f + 2.0f*params[RESONANCE_TRIM_PARAM].value)*inputs[RESONANCE_INPUT].value;
	Wave_resonance_with_mod = clampf(Wave_resonance_with_mod, 0.0, 1.0);
	float Wave_resonance_with_mod_value = Wave_resonance_with_mod;

	float Wave_drive_with_mod = params[DRIVE_PARAM].value;
	Wave_drive_with_mod += 0.1*(-1.0f + 2.0f*params[DRIVE_TRIM_PARAM].value)*inputs[DRIVE_INPUT].value;
	Wave_drive_with_mod = clampf(Wave_drive_with_mod, 0.0, 1.0);

	float4x32 Wave_in = zeros;
	Wave_in[0] = 0.1*inputs[IN1_INPUT].value;
	Wave_in[1] = 0.1*inputs[IN2_INPUT].value;

	float gain = 1.0;
	if (mode_with_mod != FILTER1_TYPE_BYPASS) {
		gain = powf(10, (40*Wave_drive_with_mod/20));
		Wave_in[0] *= gain;
		Wave_in[1] *= gain;
	}

	float4x32 Wave_out = {0.0, 0.0, 0.0, 0.0};
	if (mode_with_mod == FILTER1_TYPE_BYPASS) {
		Wave_out = Wave_in;
	}
	else {
		Wave_out = vcf->tick_simd(system_sample_rate, Wave_frequency_with_mod_value, Wave_resonance_with_mod_value, mode_with_mod, 4, Wave_in);
	}

	Wave_out[0] *= tanh(1.0)/tanh(gain);
	Wave_out[1] *= tanh(1.0)/tanh(gain);

	if (cross_fade) {
		float4x32 Wave_in_prev = zeros;
		Wave_in_prev[0] = 0.1*inputs[IN1_INPUT].value;
		Wave_in_prev[1] = 0.1*inputs[IN2_INPUT].value;

		float gain = 1.0;
		if (mode_with_mod_prev_cf != FILTER1_TYPE_BYPASS) {
			gain = powf(10, (40*Wave_drive_with_mod/20));
			Wave_in_prev[0] *= gain;
			Wave_in_prev[1] *= gain;
		}

		float4x32 Wave_out_prev = {0.0, 0.0, 0.0, 0.0};
		if (mode_with_mod_prev_cf == FILTER1_TYPE_BYPASS) {
			Wave_out_prev = Wave_in_prev;
		}
		else {
			Wave_out_prev = vcf_prev->tick_simd(system_sample_rate, Wave_frequency_with_mod_value, Wave_resonance_with_mod_value, mode_with_mod_prev_cf, 4, Wave_in_prev);
		}

		Wave_out_prev[0] *= tanh(1.0)/tanh(gain);
		Wave_out_prev[1] *= tanh(1.0)/tanh(gain);

		float cross_fader = (float)cross_fade_counter/system_sample_rate;
		Wave_out[0] = cross_fader*Wave_out[0] + (1.0-cross_fader)*Wave_out_prev[0];
		Wave_out[1] = cross_fader*Wave_out[1] + (1.0-cross_fader)*Wave_out_prev[1];

		if (cross_fade_counter < system_sample_rate) {
        	cross_fade_counter += cross_fade_increment;
        }
		if (cross_fade_counter >= system_sample_rate) {
            cross_fade = false;
        }
	}

	float Wave_mix_with_mod = params[MIX_PARAM].value;
	Wave_mix_with_mod += 0.1*inputs[MIX_INPUT].value;
	Wave_mix_with_mod = clampf(Wave_mix_with_mod, 0.0, 1.0);

	outputs[OUT1_OUTPUT].value = (1.0f - Wave_mix_with_mod)*inputs[IN1_INPUT].value + Wave_mix_with_mod*10*Wave_out[0];
	outputs[OUT2_OUTPUT].value = (1.0f - Wave_mix_with_mod)*inputs[IN2_INPUT].value + Wave_mix_with_mod*10*Wave_out[1];
	*/
}

struct XFXWaveLargeKnob : SVGKnob {
    XFXWaveLargeKnob() {
        box.size = Vec(54, 54);
        minAngle = -0.75*M_PI;
        maxAngle = 0.75*M_PI;
        setSVG(SVG::load(assetPlugin(plugin, "res/XFXWaveLargeKnob.svg")));
    }
};

struct XFXWaveLargeSnapKnob : SVGKnob {
    XFXWaveLargeSnapKnob() {
        box.size = Vec(54, 54);
        minAngle = -0.75*M_PI;
        maxAngle = 0.75*M_PI;
        setSVG(SVG::load(assetPlugin(plugin, "res/XFXWaveLargeKnob.svg")));
		snap = true;
    }
};

struct XFXWaveSmallKnob : SVGKnob {
    XFXWaveSmallKnob() {
        box.size = Vec(36, 36);
        minAngle = -0.75*M_PI;
        maxAngle = 0.75*M_PI;
        setSVG(SVG::load(assetPlugin(plugin, "res/XFXWaveSmallKnob.svg")));
    }
};

struct XFXWaveSmallSnapKnob : SVGKnob {
    XFXWaveSmallSnapKnob() {
        box.size = Vec(36, 36);
        minAngle = -0.75*M_PI;
        maxAngle = 0.75*M_PI;
        setSVG(SVG::load(assetPlugin(plugin, "res/XFXWaveSmallKnob.svg")));
		snap = true;
    }
};

struct XFXWavePort : SVGPort {
	XFXWavePort() {
		background->svg = SVG::load(assetPlugin(plugin, "res/XFXWavePort.svg"));
		background->wrap();
		box.size = background->box.size;
	}
};

struct XFXWaveSwitch : SVGSwitch, ToggleSwitch {
	XFXWaveSwitch() {
		addFrame(SVG::load(assetPlugin(plugin, "res/XFXWaveSwitch0.svg")));
		addFrame(SVG::load(assetPlugin(plugin, "res/XFXWaveSwitch1.svg")));
	}
};

struct XFXWaveBrowseButton : SVGSwitch, MomentarySwitch {
	XFXWaveBrowseButton() {
		addFrame(SVG::load(assetPlugin(plugin, "res/XFXWaveBrowseButton.svg")));
		addFrame(SVG::load(assetPlugin(plugin, "res/XFXWaveBrowseButton.svg")));
	}
};

static const char *mod_display_names[] = {
	"Off",
	"FM",
	"PD",
	"RM",
	"Sync",
	"Inv",
	"Rev",
	"Dec",
	"Quan",
	"Clip",
	"Fold",
	"Sat",
	"Pinch",
	"Gate",
	"Juno",
	"Mirror",
	"Zoom",
	"Wrap",
	"LP",
	"HP",
	"Phase",
	"In",
	"Out",
	"Sine",
    "Even",
    "Odd",
};

static const char *mod_menu_names[] = {
	"Off",
	"Frequency Modulation",
	"Phase Distortion",
	"Ring Modulation",
	"Hard Sync",
	"Invert",
	"Reverse",
	"Decimate",
	"Quantize",
	"Hard Clip",
	"Foldback",
	"Saturate",
	"Pinch",
	"Gate",
	"Juno",
	"Mirror Sync",
	"Zoom In",
	"Wrap",
	"Lowpass Filter",
	"Highpass Filter",
	"Phase Shift",
	"Bend Inward",
	"Bend Outward",
	"Sine Shaper",
    "Even Harmonics",
    "Odd Harmonics",
};

struct XFXWaveDisplayItem : MenuItem {
	XFXWaveModule *module;
	int mod_num;
	int num;

	void onAction(EventAction &e) override {
		switch (mod_num) {
		case 1:
			module->settings.mod1_mode = num;
			break;
		case 2:
			module->settings.mod2_mode = num;
			break;
		case 3:
			module->settings.mod3_mode = num;
			break;
		}
	}

	void step() override {
		switch (mod_num) {
		case 1:
			rightText = (module->settings.mod1_mode == num) ? "✔" : "";
			break;
		case 2:
			rightText = (module->settings.mod2_mode == num) ? "✔" : "";
			break;
		case 3:
			rightText = (module->settings.mod3_mode == num) ? "✔" : "";
			break;
		}
		MenuItem::step();
	}
};

struct XFXWaveDisplay : OpaqueWidget {
	XFXWaveModule *module;
	std::shared_ptr<Font> font;
	int mod_num;

	XFXWaveDisplay() {
		font = Font::load(assetPlugin(plugin, "res/Segment14.ttf"));
	}

	void draw(NVGcontext *vg) override {
		/*
		NVGcolor backgroundColor = nvgRGB(255, 255, 255);
		NVGcolor borderColor = nvgRGB(255, 0, 0);
		nvgBeginPath(vg);
		nvgRoundedRect(vg, 0.0, 0.0, box.size.x, box.size.y, 5.0);
		nvgFillColor(vg, backgroundColor);
		nvgFill(vg);
		nvgStrokeWidth(vg, 1.0);
		nvgStrokeColor(vg, borderColor);
		nvgStroke(vg);
		*/

		nvgFontSize(vg, 10);
		nvgFontFaceId(vg, font->handle);
		nvgTextLetterSpacing(vg, 2.5);

		Vec textPos = Vec(5, 16);
		NVGcolor textColor = nvgRGB(0x00, 1.2*0xaa, 1.2*0xb7);
		nvgFillColor(vg, nvgTransRGBA(textColor, 20));
		nvgText(vg, textPos.x, textPos.y, "~~~~~~", NULL);
		nvgFillColor(vg, textColor);
		switch (mod_num) {
		case 1:
			nvgText(vg, textPos.x, textPos.y, mod_display_names[module->settings.mod1_mode], NULL);
			break;
		case 2:
			nvgText(vg, textPos.x, textPos.y, mod_display_names[module->settings.mod2_mode], NULL);
			break;
		case 3:
			nvgText(vg, textPos.x, textPos.y, mod_display_names[module->settings.mod3_mode], NULL);
			break;
		}
	}

	void onMouseDown(EventMouseDown &e) override {
		if (e.button != 0) {
			return;
		}
		Menu *menu = gScene->createMenu();

		for (int i = 0; i < NUM_MOD_MODES; i++) {
			menu->addChild(construct<XFXWaveDisplayItem>(&MenuItem::text, mod_menu_names[i], &XFXWaveDisplayItem::module, module, &XFXWaveDisplayItem::mod_num, mod_num, &XFXWaveDisplayItem::num, i));
		}
		
		e.target = this;
		e.consumed = true;
	}
};

XFXWaveModuleWidget::XFXWaveModuleWidget() {
	XFXWaveModule *module = new XFXWaveModule();
	setModule(module);
	box.size = Vec(26*RACK_GRID_WIDTH, RACK_GRID_HEIGHT);

	{
		SVGPanel *panel = new SVGPanel();
		panel->box.size = box.size;
		panel->setBackground(SVG::load(assetPlugin(plugin, "res/XFXWavePanel.svg")));
		addChild(panel);
	}

	{
		XFXWaveDisplay *display = new XFXWaveDisplay();
		display->box.pos = Vec(267, 64);
		display->box.size = Vec(72, 22);
		display->module = module;
		display->mod_num = 1;
		addChild(display);
	}

	{
		XFXWaveDisplay *display = new XFXWaveDisplay();
		display->box.pos = Vec(267, 152);
		display->box.size = Vec(72, 22);
		display->module = module;
		display->mod_num = 2;
		addChild(display);
	}

	{
		XFXWaveDisplay *display = new XFXWaveDisplay();
		display->box.pos = Vec(267, 240);
		display->box.size = Vec(72, 22);
		display->module = module;
		display->mod_num = 3;
		addChild(display);
	}

	addChild(createScrew<ScrewSilver>(Vec(RACK_GRID_WIDTH, 0)));
	addChild(createScrew<ScrewSilver>(Vec(box.size.x - 2 * RACK_GRID_WIDTH, 0)));
	addChild(createScrew<ScrewSilver>(Vec(RACK_GRID_WIDTH, RACK_GRID_HEIGHT - RACK_GRID_WIDTH)));
	addChild(createScrew<ScrewSilver>(Vec(box.size.x - 2 * RACK_GRID_WIDTH, RACK_GRID_HEIGHT - RACK_GRID_WIDTH)));

	addParam(createParam<XFXWaveLargeKnob>(Vec(56 - 39.74/2, 170 - 39.74/2), module, XFXWaveModule::POSITION_PARAM, 0.0, 1.0, 0.0));
	addParam(createParam<XFXWaveLargeKnob>(Vec(112 - 39.74/2, 170 - 39.74/2), module, XFXWaveModule::NOISE_PARAM, 0.0, 1.0, 0.0));

	addInput(createInput<XFXWavePort>(Vec(56 - 11.635, 211 - 10.08), module, XFXWaveModule::POSITION_INPUT));
	addInput(createInput<XFXWavePort>(Vec(112 - 11.635, 211 - 10.08), module, XFXWaveModule::NOISE_INPUT));

	addParam(createParam<XFXWaveSmallSnapKnob>(Vec(170 - 25.78/2, 164 - 25.78/2), module, XFXWaveModule::DENSITY_PARAM, 0.0, 7.0, 0.0));
	addParam(createParam<XFXWaveSmallKnob>(Vec(170 - 25.78/2, 216 - 25.78/2), module, XFXWaveModule::SPREAD_PARAM, 0.0, 1.0, 0.0));

	addParam(createParam<XFXWaveLargeSnapKnob>(Vec(236 - 39.74/2, 91 + 0.0*(293 - 91) - 39.74/2), module, XFXWaveModule::OCTAVE_PARAM, 0.0, 6.0, 3.0));
	addParam(createParam<XFXWaveLargeSnapKnob>(Vec(236 - 39.74/2, 91 + 0.33*(293 - 91) - 39.74/2), module, XFXWaveModule::SEMI_PARAM, 0.0, 22.0, 11.0));
	addParam(createParam<XFXWaveLargeKnob>(Vec(236 - 39.74/2, 91 + 0.66*(293 - 91) - 39.74/2), module, XFXWaveModule::FINE_PARAM, 0.0, 1.0, 0.5));
	addParam(createParam<XFXWaveLargeKnob>(Vec(236 - 39.74/2, 91 + 1.0*(293 - 91)  - 39.74/2), module, XFXWaveModule::LEVEL_PARAM, 0.0, 1.0, 0.7));

	addParam(createParam<XFXWaveSmallKnob>(Vec(290 - 25.78/2, 108.5 - 25.78/2), module, XFXWaveModule::MOD1_AMOUNT_PARAM, 0.0, 1.0, 0.0));
	addInput(createInput<XFXWavePort>(Vec(322 - 11.635, 108.5 - 10.08), module, XFXWaveModule::MOD1_AMOUNT_INPUT));
	addParam(createParam<XFXWaveSwitch>(Vec(357 - 12.13/2, 74.5 - 20.56/2), module, XFXWaveModule::MOD1_POST_PARAM, 0.0, 1.0, 0.0));

	addParam(createParam<XFXWaveSmallKnob>(Vec(290 - 25.78/2, 196.5 - 25.78/2), module, XFXWaveModule::MOD2_AMOUNT_PARAM, 0.0, 1.0, 0.0));
	addInput(createInput<XFXWavePort>(Vec(322 - 11.635, 196.5 - 10.08), module, XFXWaveModule::MOD2_AMOUNT_INPUT));
	addParam(createParam<XFXWaveSwitch>(Vec(357 - 12.13/2, 162.5 - 20.56/2), module, XFXWaveModule::MOD2_POST_PARAM, 0.0, 1.0, 0.0));

	addParam(createParam<XFXWaveSmallKnob>(Vec(290 - 25.78/2, 284.5 - 25.78/2), module, XFXWaveModule::MOD3_AMOUNT_PARAM, 0.0, 1.0, 0.0));
	addInput(createInput<XFXWavePort>(Vec(322 - 11.635, 284.5 - 10.08), module, XFXWaveModule::MOD3_AMOUNT_INPUT));
	addParam(createParam<XFXWaveSwitch>(Vec(357 - 12.13/2, 250.5 - 20.56/2), module, XFXWaveModule::MOD3_POST_PARAM, 0.0, 1.0, 0.0));

	addInput(createInput<XFXWavePort>(Vec(262.3 - 11.635, 328 - 10.08), module, XFXWaveModule::FREQUENCY_INPUT));
	addInput(createInput<XFXWavePort>(Vec(290.0 - 11.635, 328 - 10.08), module, XFXWaveModule::FM_INPUT));

	addOutput(createOutput<XFXWavePort>(Vec(329.0 - 11.635, 328 - 10.08), module, XFXWaveModule::OUT1_OUTPUT));
	addOutput(createOutput<XFXWavePort>(Vec(356.7 - 11.635, 328 - 10.08), module, XFXWaveModule::OUT1_OUTPUT));
}
