#include "XFXWave.hpp"
#include "types.h"
#include "simd.h"
#include "circular.h"
#include "oversample.h"
#include "vcf.h"

#define NUM_MODES 36

struct SettingsData {
	int mode;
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

	int mode_with_mod;
	int mode_with_mod_prev;
	int mode_with_mod_prev_cf;

	vcf_t *vcf;
	vcf_t *vcf_prev;

	float cross_fade_counter;
	float cross_fade_increment;
	bool cross_fade;

	SettingsData settings;

	XFXWaveModule() : Module(NUM_PARAMS, NUM_INPUTS, NUM_OUTPUTS, NUM_LIGHTS) {
		settings.mode = 1;
		mode_with_mod = 1;
		mode_with_mod_prev = 1;
		mode_with_mod_prev_cf = 1;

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
		json_t *modeJ = json_integer(settings.mode);
		json_object_set_new(rootJ, "mode", modeJ);
		return rootJ;
	}

	void fromJson(json_t *rootJ) override {
		json_t *modeJ = json_object_get(rootJ, "mode");
		if (modeJ) {
			settings.mode = json_integer_value(modeJ);
		}
	}

	void randomize() override {
		settings.mode = rand() % NUM_MODES;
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

static const char *mode_display_names[] = {
    "Bypass",
    "S-K LP 12",
    "S-K HP 6",
    "SVF LP 12",
    "SVF LP 24",
    "SVF BP 6",
    "SVF BP 12",
    "SVF HP 12",
    "SVF HP 24",
	"SVF Peak 12",
	"SVF Peak 24",
    "LD LP 6",
    "LD LP 12",
    "LD LP 18",
    "LD LP 24",
    "LD BP 6",
    "LD BP 12",
    "LD HP 6",
    "LD HP 12",
    "LD HP 18",
    "LD HP 24",
    "LD HP 12 + LP 6",
    "LD HP 18 + LP 6",
    "LD Notch",
    "LD Notch + LP 6",
    "LD Phase",
    "LD Phase + LP 6",
	"Diode",
    "Dual Reso 1",
    "Dual Reso 2",
    "Dual Reso 3",
    "Comb +",
    "Comb -",
	"FM",
	"RM",
	"BITCRUSH",
};

static const char *mode_menu_names[] = {
	"Bypass",
	"Sallen-Key Lowpass 12",
	"Sallen-Key Highpass 6",
	"State Variable Lowpass 12",
	"State Variable Lowpass 24",
	"State Variable Bandpass 6",
	"State Variable Bandpass 12",
	"State Variable Highpass 12",
	"State Variable Highpass 24",
	"State Variable Peak 12",
	"State Variable Peak 24",
	"Transistor Ladder Lowpass 6",
	"Transistor Ladder Lowpass 12",
	"Transistor Ladder Lowpass 18",
	"Transistor Ladder Lowpass 24",
	"Transistor Ladder Bandpass 6",
	"Transistor Ladder Bandpass 12",
	"Transistor Ladder Highpass 6",
	"Transistor Ladder Highpass 12",
	"Transistor Ladder Highpass 18",
	"Transistor Ladder Highpass 24",
	"Transistor Ladder Highpass 12 + Lowpass 6",
	"Transistor Ladder Highpass 18 + Lowpass 6",
	"Transistor Ladder Notch",
	"Transistor Ladder Notch + Lowpass 6",
	"Transistor Ladder Phase",
	"Transistor Ladder Phase + Lowpass 6",
	"Diode Ladder",
	"Dual Resonator 1",
	"Dual Resonator 2",
	"Dual Resonator 3",
	"Comb +",
	"Comb -",
	"FM",
	"RM",
	"Bitcrusher",
};

struct XFXWaveDisplayItem : MenuItem {
	XFXWaveModule *module;
	int num;

	void onAction(EventAction &e) override {
		module->settings.mode = num;
	}

	void step() override {
		rightText = (module->settings.mode == num) ? "✔" : "";
		MenuItem::step();
	}
};


struct SallenKeyMenu : MenuItem {
	XFXWaveModule *module;

	Menu *createChildMenu() override {
		Menu *menu = new Menu();
		for (int i = 1; i < 3; i++) {
			menu->addChild(construct<XFXWaveDisplayItem>(&MenuEntry::text, mode_menu_names[i], &XFXWaveDisplayItem::module, module, &XFXWaveDisplayItem::num, i));
		}
		return menu;
	}
};

struct StateVariableMenu : MenuItem {
	XFXWaveModule *module;

	Menu *createChildMenu() override {
		Menu *menu = new Menu();
		for (int i = 3; i < 11; i++) {
			menu->addChild(construct<XFXWaveDisplayItem>(&MenuItem::text, mode_menu_names[i], &XFXWaveDisplayItem::module, module, &XFXWaveDisplayItem::num, i));
		}
		return menu;
	}
};

struct LadderMenu : MenuItem {
	XFXWaveModule *module;

	Menu *createChildMenu() override {
		Menu *menu = new Menu();
		for (int i = 11; i < 27; i++) {
			menu->addChild(construct<XFXWaveDisplayItem>(&MenuItem::text, mode_menu_names[i], &XFXWaveDisplayItem::module, module, &XFXWaveDisplayItem::num, i));
		}
		return menu;
	}
};

struct DualResonatorMenu : MenuItem {
	XFXWaveModule *module;

	Menu *createChildMenu() override {
		Menu *menu = new Menu();
		for (int i = 28; i < 31; i++) {
			menu->addChild(construct<XFXWaveDisplayItem>(&MenuItem::text, mode_menu_names[i], &XFXWaveDisplayItem::module, module, &XFXWaveDisplayItem::num, i));
		}
		return menu;
	}
};

struct CombMenu : MenuItem {
	XFXWaveModule *module;

	Menu *createChildMenu() override {
		Menu *menu = new Menu();
		for (int i = 31; i < 33; i++) {
			menu->addChild(construct<XFXWaveDisplayItem>(&MenuItem::text, mode_menu_names[i], &XFXWaveDisplayItem::module, module, &XFXWaveDisplayItem::num, i));
		}
		return menu;
	}
};

struct XFXWaveDisplay : OpaqueWidget {
	XFXWaveModule *module;
	std::shared_ptr<Font> font;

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

		Vec textPos = Vec(9, 15);
		NVGcolor textColor = nvgRGB(0xaf, 0xd2, 0x2c);
		nvgFillColor(vg, nvgTransRGBA(textColor, 20));
		nvgText(vg, textPos.x, textPos.y, "~~~~~~~~~~~~~~~", NULL);
		nvgFillColor(vg, textColor);
		nvgText(vg, textPos.x, textPos.y, mode_display_names[module->mode_with_mod], NULL);
	}

	void onMouseDown(EventMouseDown &e) override {
		if (e.button != 0) {
			return;
		}
		Menu *menu = gScene->createMenu();

		menu->addChild(construct<XFXWaveDisplayItem>(&MenuItem::text, mode_menu_names[FILTER1_TYPE_BYPASS], &XFXWaveDisplayItem::module, module, &XFXWaveDisplayItem::num, FILTER1_TYPE_BYPASS));
		menu->addChild(construct<SallenKeyMenu>(&MenuItem::text, "Sallen-Key", &SallenKeyMenu::module, module));
		menu->addChild(construct<StateVariableMenu>(&MenuItem::text, "State Variable", &StateVariableMenu::module, module));
		menu->addChild(construct<LadderMenu>(&MenuItem::text, "Transistor Ladder", &LadderMenu::module, module));
		menu->addChild(construct<XFXWaveDisplayItem>(&MenuItem::text, mode_menu_names[FILTER1_TYPE_DIODE], &XFXWaveDisplayItem::module, module, &XFXWaveDisplayItem::num, FILTER1_TYPE_DIODE));
		menu->addChild(construct<DualResonatorMenu>(&MenuItem::text, "Dual Resonator", &DualResonatorMenu::module, module));
		menu->addChild(construct<CombMenu>(&MenuItem::text, "Comb", &CombMenu::module, module));
		menu->addChild(construct<XFXWaveDisplayItem>(&MenuItem::text, mode_menu_names[FILTER1_TYPE_FM], &XFXWaveDisplayItem::module, module, &XFXWaveDisplayItem::num, FILTER1_TYPE_FM));
		menu->addChild(construct<XFXWaveDisplayItem>(&MenuItem::text, mode_menu_names[FILTER1_TYPE_RM], &XFXWaveDisplayItem::module, module, &XFXWaveDisplayItem::num, FILTER1_TYPE_RM));
		menu->addChild(construct<XFXWaveDisplayItem>(&MenuItem::text, mode_menu_names[FILTER1_TYPE_BITCRUSH], &XFXWaveDisplayItem::module, module, &XFXWaveDisplayItem::num, FILTER1_TYPE_BITCRUSH));
		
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

	addParam(createParam<XFXWaveLargeSnapKnob>(Vec(236 - 39.74/2, 91 - 39.74/2), module, XFXWaveModule::OCTAVE_PARAM, 0.0, 6.0, 3.0));
	addParam(createParam<XFXWaveLargeSnapKnob>(Vec(236 - 39.74/2, 163 - 39.74/2), module, XFXWaveModule::SEMI_PARAM, 0.0, 22.0, 11.0));
	addParam(createParam<XFXWaveLargeKnob>(Vec(236 - 39.74/2, 235 - 39.74/2), module, XFXWaveModule::FINE_PARAM, 0.0, 1.0, 0.5));
	addParam(createParam<XFXWaveLargeKnob>(Vec(236 - 39.74/2, 307 - 39.74/2), module, XFXWaveModule::LEVEL_PARAM, 0.0, 1.0, 0.7));

/*
	{
		XFXWaveDisplay *display = new XFXWaveDisplay();
		display->box.pos = Vec(15, 219);
		display->box.size = Vec(box.size.x - 30, 22);
		display->module = module;
		addChild(display);
	}

	addParam(createParam<XFXWaveMediumKnob>(Vec(0.2*box.size.x - 39.74/2, 94.3 - 39.74/2), module, XFXWaveModule::DRIVE_PARAM, 0.0, 1.0, 0.0));
	addParam(createParam<XFXWaveSmallKnob>(Vec(0.2*box.size.x - 25.78/2, 141.8 - 25.78/2), module, XFXWaveModule::DRIVE_TRIM_PARAM, 0.0, 1.0, 0.5));
	addInput(createInput<XFXWavePort>(Vec(0.2*box.size.x - 11.635, 177.0 - 10.08), module, XFXWaveModule::DRIVE_INPUT));

	addParam(createParam<XFXWaveLargeKnob>(Vec(0.5*box.size.x - 50.14/2, 94.3 - 50.14/2), module, XFXWaveModule::FREQUENCY_PARAM, 0.0, 1.0, 0.25));
	addParam(createParam<XFXWaveSmallKnob>(Vec(0.5*box.size.x - 25.78/2, 141.8 - 25.78/2), module, XFXWaveModule::FREQUENCY_TRIM_PARAM, 0.0, 1.0, 0.5));
	addInput(createInput<XFXWavePort>(Vec(0.5*box.size.x - 11.635, 177.0 - 10.08), module, XFXWaveModule::FREQUENCY_INPUT));

	addParam(createParam<XFXWaveMediumKnob>(Vec(0.8*box.size.x - 39.74/2, 94.3 - 39.74/2), module, XFXWaveModule::RESONANCE_PARAM, 0.0, 1.0, 0.0));
	addParam(createParam<XFXWaveSmallKnob>(Vec(0.8*box.size.x - 25.78/2, 141.8 - 25.78/2), module, XFXWaveModule::RESONANCE_TRIM_PARAM, 0.0, 1.0, 0.5));
	addInput(createInput<XFXWavePort>(Vec(0.8*box.size.x - 11.635, 177.0 - 10.08), module, XFXWaveModule::RESONANCE_INPUT));

	addParam(createParam<XFXWaveMediumKnob>(Vec(box.size.x/2 - 39.74/2, 270 - 39.74/2), module, XFXWaveModule::MIX_PARAM, 0.0, 1.0, 1.0));
	addInput(createInput<XFXWavePort>(Vec(box.size.x/2 - 50 - 11.635, 270 - 10.08), module, XFXWaveModule::MODE_INPUT));
	addInput(createInput<XFXWavePort>(Vec(box.size.x/2 + 50 - 11.635, 270 - 10.08), module, XFXWaveModule::MIX_INPUT));

	addInput(createInput<XFXWavePort>(Vec(33.5 - 11.635, 320.6 - 10.08), module, XFXWaveModule::IN1_INPUT));
	addInput(createInput<XFXWavePort>(Vec(61.5 - 11.635, 320.6 - 10.08), module, XFXWaveModule::IN2_INPUT));

	addOutput(createOutput<XFXWavePort>(Vec(145.5 - 11.635, 320.6 - 10.08), module, XFXWaveModule::OUT1_OUTPUT));
	addOutput(createOutput<XFXWavePort>(Vec(173.8 - 11.635, 320.6 - 10.08), module, XFXWaveModule::OUT2_OUTPUT));
*/
}
