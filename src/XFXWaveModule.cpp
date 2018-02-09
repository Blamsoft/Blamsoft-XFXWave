#include "XFXWave.hpp"
#include "types.h"
#include "simd.h"
#define DR_WAV_IMPLEMENTATION
#include "dr_wav.h"
#include "kiss_fftr.h"
#include "complex.h"

#define NUM_MOD_MODES 26
#define NUM_WAVETABLES 67
#define WAVETABLE_FRAME_SIZE 2048
#define WAVETABLE_NUM_FRAMES 256

#define my_fabs(a) (((a) < 0) ? -(a) : (a)) 

static const char *wavetable_files[] = {
    "Basic Waves.wav",
    "Basic PWM.wav",
    "Digital 1.wav",
    "Digital 2.wav",
    "Digital 3.wav",
    "Digital 4.wav",
    "Digital 5.wav",
    "Digital 6.wav",
    "Exode PWM 1.wav",
    "Exode PWM 2.wav",
    "Exode PWM 3.wav",
    "Exode PWM 4.wav",
    "Exode Table 1.wav",
    "Exode Table 2.wav",
    "Exode Table 3.wav",
    "Exode Table 4.wav",
    "Exode Table 5.wav",
    "Exode Table 6.wav",
    "Exode Table 7.wav",
    "FM Ratio 1-2.wav",
    "FM Ratio 2-1.wav",
    "Modern Babel.wav",
    "Modern Chatter.wav",
    "Modern Plasma.wav",
    "Modern Rotor.wav",
    "Modern Vosim.wav",
    "Modern Wubbly.wav",
    "Modern Yai.wav",
    "Modern Zero.wav",
    "PD Double-Sine.wav",
    "PD Pulse.wav",
    "PD Res 1.wav",
    "PD Res 2.wav",
    "PD Res 3.wav",
    "PD Saw-Pulse.wav",
    "PD Saw.wav",
    "PD Square.wav",
    "Sinc Saw.wav",
    "Sinc Sine.wav",
    "Sinc Square.wav",
    "Sine Harmonics 1.wav",
    "Sine Harmonics 2.wav",
    "Sine Harmonics 3.wav",
    "Sine Table 1.wav",
    "Sine Table 2.wav",
    "Sine Table 3.wav",
    "Sine Table 4.wav",
    "Sine Table 5.wav",
    "Video Game.wav",
    "Viking.wav",
    "VS Waves 1.wav",
    "VS Waves 2.wav",
    "VS Waves 3.wav",
    "XTable Actinium.wav",
    "XTable Bohrium.wav",
    "XTable Chip.wav",
    "XTable Digger.wav",
    "XTable Formant.wav",
    "XTable Gnat.wav",
    "XTable Growler.wav",
    "XTable Metazoa.wav",
    "XTable Overwatch.wav",
    "XTable Spectral.wav",
    "XTable Squarer.wav",
    "XTable PWM 1.wav",
    "XTable PWM 2.wav",
    "XTable PWM 3.wav",
};

struct SettingsData {
	int wavetable;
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

	SettingsData settings;
	std::string plugin_path;
	float wavetable_data[WAVETABLE_NUM_FRAMES*WAVETABLE_FRAME_SIZE];
	kiss_fftr_cfg fft_cfg;
	kiss_fftr_cfg ifft_cfg;
	
	XFXWaveModule() : Module(NUM_PARAMS, NUM_INPUTS, NUM_OUTPUTS, NUM_LIGHTS) {
		settings.wavetable = 0;
		settings.mod1_mode = 0;
		settings.mod2_mode = 0;
		settings.mod3_mode = 0;

		fft_cfg = kiss_fftr_alloc(WAVETABLE_FRAME_SIZE, false, 0, 0);
		ifft_cfg = kiss_fftr_alloc(WAVETABLE_FRAME_SIZE, true, 0, 0);
	}

	~XFXWaveModule() {
		free(fft_cfg);
		free(ifft_cfg);
	}

	json_t *toJson() override {
		json_t *rootJ = json_object();
		json_t *wavetableJ = json_integer(settings.wavetable);
		json_object_set_new(rootJ, "wavetable", wavetableJ);
		json_t *mod1_modeJ = json_integer(settings.mod1_mode);
		json_object_set_new(rootJ, "mod1_mode", mod1_modeJ);
		json_t *mod2_modeJ = json_integer(settings.mod2_mode);
		json_object_set_new(rootJ, "mod2_mode", mod2_modeJ);
		json_t *mod3_modeJ = json_integer(settings.mod3_mode);
		json_object_set_new(rootJ, "mod3_mode", mod3_modeJ);
		return rootJ;
	}

	void fromJson(json_t *rootJ) override {
		json_t *wavetableJ = json_object_get(rootJ, "wavetable");
		if (wavetableJ) {
			settings.wavetable = json_integer_value(wavetableJ);
			loadWavetable();
		}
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
		settings.wavetable = rand() % NUM_WAVETABLES;
		settings.mod1_mode = rand() % NUM_MOD_MODES;
		settings.mod2_mode = rand() % NUM_MOD_MODES;
		settings.mod3_mode = rand() % NUM_MOD_MODES;
	}

	void reset() override {
		settings.wavetable = 0;
		settings.mod1_mode = 0;
		settings.mod2_mode = 0;
		settings.mod3_mode = 0;
	}
	
	void loadWavetable(void);
	void step() override;
};

void XFXWaveModule::loadWavetable(void) {
	unsigned int channels;
	unsigned int sample_rate;
	drwav_uint64 total_sample_count;
	std::string wavetable_path = plugin_path + "/res/" + wavetable_files[settings.wavetable];
	float *sample_data = drwav_open_and_read_file_f32(wavetable_path.c_str(), &channels, &sample_rate, &total_sample_count);
	if (sample_data == NULL) {
		printf("Error: %s\n", wavetable_path.c_str());
		return;
	}

	if (total_sample_count == WAVETABLE_NUM_FRAMES*WAVETABLE_FRAME_SIZE) {
		for (int i = 0; i < WAVETABLE_NUM_FRAMES*WAVETABLE_FRAME_SIZE; i++) {
			wavetable_data[i] = sample_data[i];
		}
	}
	else if (total_sample_count % WAVETABLE_FRAME_SIZE == 0 && total_sample_count < WAVETABLE_NUM_FRAMES*WAVETABLE_FRAME_SIZE) {
		int number_of_frames = (int)total_sample_count/WAVETABLE_FRAME_SIZE;
		// morph
		TJBox_Float32 section_size = (TJBox_Float32)WAVETABLE_NUM_FRAMES/(number_of_frames-1);
		TJBox_Float32 samples_0[WAVETABLE_FRAME_SIZE];
		TJBox_Float32 samples_1[WAVETABLE_FRAME_SIZE];
		complex_t complex_values_0[WAVETABLE_FRAME_SIZE/2];
		complex_t complex_values_1[WAVETABLE_FRAME_SIZE/2];
		TJBox_Float32 section_begin = 0.0;
		int j_prev = -1;
		kiss_fft_cpx *samples_0_complex = new kiss_fft_cpx[WAVETABLE_FRAME_SIZE/2+1];
		kiss_fft_cpx *samples_1_complex = new kiss_fft_cpx[WAVETABLE_FRAME_SIZE/2+1];
		for (int i = 0; i < WAVETABLE_NUM_FRAMES; i++) {
			int j = (int)(i/section_size);
			if (j != j_prev) {
				section_begin = j*section_size;
				for (int k = 0; k < WAVETABLE_FRAME_SIZE; k++) {
					samples_0[k] = sample_data[WAVETABLE_FRAME_SIZE*(j+0) + k];
				}
				for (int k = 0; k < WAVETABLE_FRAME_SIZE; k++) {
					samples_1[k] = sample_data[WAVETABLE_FRAME_SIZE*(j+1) + k];
				}
				kiss_fftr(fft_cfg, samples_0, samples_0_complex);
				kiss_fftr(fft_cfg, samples_1, samples_1_complex);
				for (int k = 0; k < WAVETABLE_FRAME_SIZE/2; k++) {
					complex_values_0[k].a = samples_0_complex[k].r;
					complex_values_0[k].b = samples_0_complex[k].i;
					complex_values_0[k].calc_polar();
					complex_values_1[k].a = samples_1_complex[k].r;
					complex_values_1[k].b = samples_1_complex[k].i;
					complex_values_1[k].calc_polar();
					if (complex_values_0[k].mag < 1e-4) {
						complex_values_0[k].arg = complex_values_1[k].arg;
					}
				}
				j_prev = j;
			}
			// morph
			TJBox_Float32 cross_fader = (i - section_begin)/section_size;
			complex_t complex_values_morph[WAVETABLE_FRAME_SIZE/2];
			for (int k = 0; k < WAVETABLE_FRAME_SIZE/2; k++) {
				complex_values_morph[k].mag = (1.0f - cross_fader)*complex_values_0[k].mag + cross_fader*complex_values_1[k].mag;
				complex_values_morph[k].arg = (1.0f - cross_fader)*complex_values_0[k].arg + cross_fader*complex_values_1[k].arg;
				complex_values_morph[k].calc_cartesian();
				samples_0_complex[k].r = complex_values_morph[k].a;
				samples_0_complex[k].i = complex_values_morph[k].b;
			}
			kiss_fftri(ifft_cfg, samples_0_complex, wavetable_data+i*WAVETABLE_FRAME_SIZE);
		}
		delete[] samples_0_complex;
		delete[] samples_1_complex;
	}
	else {
		// error
	}
	// normalize
	if (settings.wavetable != 64 && settings.wavetable != 65 && settings.wavetable != 66) {
		for (int i = 0; i < WAVETABLE_NUM_FRAMES; i++) {
			// x_max = max(x);
			// x_min = min(x);
			TJBox_Float32 my_min = +1.0;
			TJBox_Float32 my_max = -1.0;
			for (int j = 0; j < WAVETABLE_FRAME_SIZE; j++) {
				int k = WAVETABLE_FRAME_SIZE*i + j;
				if (wavetable_data[k] < my_min) {
					my_min = wavetable_data[k];
				}
				if (wavetable_data[k] > my_max) {
					my_max = wavetable_data[k];
				}
			}
			// x = x - (x_max + x_min)/2;
			if (my_max > my_min) {
				for (int j = 0; j < WAVETABLE_FRAME_SIZE; j++) {
					int k = WAVETABLE_FRAME_SIZE*i + j;
					wavetable_data[k] = wavetable_data[k] - (my_max + my_min)/2;
				}
			}
			// x_max = max(x);
			TJBox_Float32 my_abs_max = 0.0;
			for (int j = 0; j < WAVETABLE_FRAME_SIZE; j++) {
				int k = WAVETABLE_FRAME_SIZE*i + j;
				if (my_fabs(wavetable_data[k]) > my_abs_max) {
					my_abs_max = my_fabs(wavetable_data[k]);
				}
			}
			// x = x/x_max;
			if (my_abs_max > 0.0) {
				for (int j = 0; j < WAVETABLE_FRAME_SIZE; j++) {
					int k = WAVETABLE_FRAME_SIZE*i + j;
					wavetable_data[k] = wavetable_data[k]/my_abs_max;
				}
			}
		}
	}

	drwav_free(sample_data);
}

void XFXWaveModule::step() {
	/*
	int system_sample_rate = engineGetsample_rate();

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

static const char *wavetable_menu_names[] = {
	"Basic Waves",
	"Basic PWM",
	"Digital 1",
	"Digital 2",
	"Digital 3",
	"Digital 4",
	"Digital 5",
	"Digital 6",
	"Exode PWM 1",
	"Exode PWM 2",
	"Exode PWM 3",
	"Exode PWM 4",
	"Exode Table 1",
	"Exode Table 2",
	"Exode Table 3",
	"Exode Table 4",
	"Exode Table 5",
	"Exode Table 6",
	"Exode Table 7",
	"FM Ratio 1-2",
	"FM Ratio 2-1",
	"Modern Babel",
	"Modern Chatter",
	"Modern Plasma",
	"Modern Rotor",
	"Modern Vosim",
	"Modern Wubbly",
	"Modern Yai",
	"Modern Zero",
	"PD Double-Sine",
	"PD Pulse",
	"PD Res 1",
	"PD Res 2",
	"PD Res 3",
	"PD Saw-Pulse",
	"PD Saw",
	"PD Square",
	"Sync Saw",
	"Sync Sine",
	"Sync Square",
	"Sine Harmonics 1",
	"Sine Harmonics 2",
	"Sine Harmonics 3",
	"Sine Table 1",
	"Sine Table 2",
	"Sine Table 3",
	"Sine Table 4",
	"Sine Table 5",
	"Video Game",
	"Viking",
	"VS Waves 1",
	"VS Waves 2",
	"VS Waves 3",
	"XTable Actinium",
	"XTable Bohrium",
	"XTable Chip",
	"XTable Digger",
	"XTable Formant",
	"XTable Gnat",
	"XTable Growler",
	"XTable Metazoa",
	"XTable Overwatch",
	"XTable Spectral",
	"XTable Squarer",
	"XTable PWM 1",
	"XTable PWM 2",
	"XTable PWM 3",
};

struct XFXWavetableDisplayItem : MenuItem {
	XFXWaveModule *module;
	int wavetable;

	void onAction(EventAction &e) override {
		module->settings.wavetable = wavetable;
		module->loadWavetable();
	}

	void step() override {
		rightText = (module->settings.wavetable == wavetable) ? "✔" : "";
		MenuItem::step();
	}
};

struct DigitalMenu : MenuItem {
	XFXWaveModule *module;

	Menu *createChildMenu() override {
		Menu *menu = new Menu();
		for (int i = 2; i < 8; i++) {
			menu->addChild(construct<XFXWavetableDisplayItem>(&MenuEntry::text, wavetable_menu_names[i], &XFXWavetableDisplayItem::module, module, &XFXWavetableDisplayItem::wavetable, i));
		}
		return menu;
	}
};

struct ExodeMenu : MenuItem {
	XFXWaveModule *module;

	Menu *createChildMenu() override {
		Menu *menu = new Menu();
		for (int i = 8; i < 19; i++) {
			menu->addChild(construct<XFXWavetableDisplayItem>(&MenuEntry::text, wavetable_menu_names[i], &XFXWavetableDisplayItem::module, module, &XFXWavetableDisplayItem::wavetable, i));
		}
		return menu;
	}
};

struct FMMenu : MenuItem {
	XFXWaveModule *module;

	Menu *createChildMenu() override {
		Menu *menu = new Menu();
		for (int i = 19; i < 21; i++) {
			menu->addChild(construct<XFXWavetableDisplayItem>(&MenuEntry::text, wavetable_menu_names[i], &XFXWavetableDisplayItem::module, module, &XFXWavetableDisplayItem::wavetable, i));
		}
		return menu;
	}
};

struct ModernMenu : MenuItem {
	XFXWaveModule *module;

	Menu *createChildMenu() override {
		Menu *menu = new Menu();
		for (int i = 21; i < 29; i++) {
			menu->addChild(construct<XFXWavetableDisplayItem>(&MenuEntry::text, wavetable_menu_names[i], &XFXWavetableDisplayItem::module, module, &XFXWavetableDisplayItem::wavetable, i));
		}
		return menu;
	}
};

struct PDMenu : MenuItem {
	XFXWaveModule *module;

	Menu *createChildMenu() override {
		Menu *menu = new Menu();
		for (int i = 29; i < 37; i++) {
			menu->addChild(construct<XFXWavetableDisplayItem>(&MenuEntry::text, wavetable_menu_names[i], &XFXWavetableDisplayItem::module, module, &XFXWavetableDisplayItem::wavetable, i));
		}
		return menu;
	}
};

struct SyncMenu : MenuItem {
	XFXWaveModule *module;

	Menu *createChildMenu() override {
		Menu *menu = new Menu();
		for (int i = 37; i < 40; i++) {
			menu->addChild(construct<XFXWavetableDisplayItem>(&MenuEntry::text, wavetable_menu_names[i], &XFXWavetableDisplayItem::module, module, &XFXWavetableDisplayItem::wavetable, i));
		}
		return menu;
	}
};

struct SineMenu : MenuItem {
	XFXWaveModule *module;

	Menu *createChildMenu() override {
		Menu *menu = new Menu();
		for (int i = 40; i < 48; i++) {
			menu->addChild(construct<XFXWavetableDisplayItem>(&MenuEntry::text, wavetable_menu_names[i], &XFXWavetableDisplayItem::module, module, &XFXWavetableDisplayItem::wavetable, i));
		}
		return menu;
	}
};

struct VSWavesMenu : MenuItem {
	XFXWaveModule *module;

	Menu *createChildMenu() override {
		Menu *menu = new Menu();
		for (int i = 50; i < 53; i++) {
			menu->addChild(construct<XFXWavetableDisplayItem>(&MenuEntry::text, wavetable_menu_names[i], &XFXWavetableDisplayItem::module, module, &XFXWavetableDisplayItem::wavetable, i));
		}
		return menu;
	}
};

struct XTableMenu : MenuItem {
	XFXWaveModule *module;

	Menu *createChildMenu() override {
		Menu *menu = new Menu();
		for (int i = 53; i < 67; i++) {
			menu->addChild(construct<XFXWavetableDisplayItem>(&MenuEntry::text, wavetable_menu_names[i], &XFXWavetableDisplayItem::module, module, &XFXWavetableDisplayItem::wavetable, i));
		}
		return menu;
	}
};

struct XFXWavetableDisplay : OpaqueWidget {
	XFXWaveModule *module;
	std::shared_ptr<Font> font;

	XFXWavetableDisplay() {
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

		nvgFontSize(vg, 9.5);
		nvgFontFaceId(vg, font->handle);
		nvgTextLetterSpacing(vg, 2.5);

		Vec textPos = Vec(8, 15);
		NVGcolor textColor = nvgRGB(0x00, 1.2*0xaa, 1.2*0xb7);
		nvgFillColor(vg, nvgTransRGBA(textColor, 20));
		nvgText(vg, textPos.x, textPos.y, "~~~~~~~~~~~~~~~~", NULL);
		nvgFillColor(vg, textColor);
		nvgText(vg, textPos.x, textPos.y, wavetable_menu_names[module->settings.wavetable], NULL);

		drawZeroLine(vg);
		drawTopLine(vg);
		drawVerticalLine(vg);
		drawWaveform(vg, module->wavetable_data + WAVETABLE_FRAME_SIZE*(int)((WAVETABLE_NUM_FRAMES-1)*module->params[XFXWaveModule::POSITION_PARAM].value + 0.5));
	}

	void drawZeroLine(NVGcontext *vg) {
		nvgSave(vg);
		nvgStrokeColor(vg, nvgRGB(0x33, 0x33, 0x33));
		Rect b = Rect(Vec(2, 19), box.size.minus(Vec(4, 22)));
		nvgScissor(vg, b.pos.x, b.pos.y-2, b.size.x, b.size.y+4);
		nvgBeginPath(vg);
		// Draw maximum display left to right
		for (int i = 0; i < WAVETABLE_FRAME_SIZE; i++) {
			float x, y;
			x = (float)i / (WAVETABLE_FRAME_SIZE - 1);
			y = 0.0;
			Vec p;
			p.x = b.pos.x + b.size.x * x;
			p.y = b.pos.y + b.size.y/2.0 - y*b.size.y/2.0;
			if (i == 0)
				nvgMoveTo(vg, p.x, p.y);
			else
				nvgLineTo(vg, p.x, p.y);
		}
		nvgLineCap(vg, NVG_ROUND);
		nvgMiterLimit(vg, 2.0);
		nvgStrokeWidth(vg, 1.0);
		nvgGlobalCompositeOperation(vg, NVG_LIGHTER);
		nvgStroke(vg);
		nvgResetScissor(vg);
		nvgRestore(vg);
	}

	void drawTopLine(NVGcontext *vg) {
		nvgSave(vg);
		nvgStrokeColor(vg, nvgRGB(0x00, 0.5*0xaa, 0.5*0xb7));
		Rect b = Rect(Vec(2, 18), box.size.minus(Vec(4, 22)));
		nvgScissor(vg, b.pos.x, b.pos.y-2, b.size.x, b.size.y+4);
		nvgBeginPath(vg);
		// Draw maximum display left to right
		for (int i = 0; i < WAVETABLE_FRAME_SIZE; i++) {
			float x, y;
			x = (float)i / (WAVETABLE_FRAME_SIZE - 1);
			y = 1.0;
			Vec p;
			p.x = b.pos.x + b.size.x * x;
			p.y = b.pos.y + b.size.y/2.0 - y*b.size.y/2.0;
			if (i == 0)
				nvgMoveTo(vg, p.x, p.y);
			else
				nvgLineTo(vg, p.x, p.y);
		}
		nvgLineCap(vg, NVG_ROUND);
		nvgMiterLimit(vg, 2.0);
		nvgStrokeWidth(vg, 1.0);
		nvgGlobalCompositeOperation(vg, NVG_LIGHTER);
		nvgStroke(vg);
		nvgResetScissor(vg);
		nvgRestore(vg);
	}

	void drawVerticalLine(NVGcontext *vg) {
		nvgSave(vg);
		nvgStrokeColor(vg, nvgRGB(0x33, 0x33, 0x33));
		Rect b = Rect(Vec(2, 19), box.size.minus(Vec(4, 22)));
		nvgScissor(vg, b.pos.x, b.pos.y-2, b.size.x, b.size.y+4);
		nvgBeginPath(vg);
		// Draw maximum display left to right
		for (int i = 0; i < WAVETABLE_FRAME_SIZE; i++) {
			float x, y;
			x = 0.5;
			y = (float)i / (WAVETABLE_FRAME_SIZE - 1);
			Vec p;
			p.x = b.pos.x + x*b.size.x;
			p.y = b.pos.y + y*b.size.y;
			if (i == 0)
				nvgMoveTo(vg, p.x, p.y);
			else
				nvgLineTo(vg, p.x, p.y);
		}
		nvgLineCap(vg, NVG_ROUND);
		nvgMiterLimit(vg, 2.0);
		nvgStrokeWidth(vg, 1.0);
		nvgGlobalCompositeOperation(vg, NVG_LIGHTER);
		nvgStroke(vg);
		nvgResetScissor(vg);
		nvgRestore(vg);
	}

	void drawWaveform(NVGcontext *vg, float *valuesY) {
		nvgSave(vg);
		nvgStrokeColor(vg, nvgRGB(0x00, 1.2*0xaa, 1.2*0xb7));
		Rect b = Rect(Vec(2, 20), box.size.minus(Vec(4, 22)));
		nvgScissor(vg, b.pos.x, b.pos.y-2, b.size.x, b.size.y+4);
		nvgBeginPath(vg);
		// Draw maximum display left to right
		for (int i = 0; i < WAVETABLE_FRAME_SIZE; i++) {
			float x, y;
			x = (float)i / (WAVETABLE_FRAME_SIZE - 1);
			y = valuesY[i];
			Vec p;
			p.x = b.pos.x + b.size.x * x;
			p.y = b.pos.y + b.size.y/2.0 - y*b.size.y/2.0;
			if (i == 0)
				nvgMoveTo(vg, p.x, p.y);
			else
				nvgLineTo(vg, p.x, p.y);
		}
		nvgLineCap(vg, NVG_ROUND);
		nvgMiterLimit(vg, 2.0);
		nvgStrokeWidth(vg, 1.0);
		nvgGlobalCompositeOperation(vg, NVG_LIGHTER);
		nvgStroke(vg);
		nvgResetScissor(vg);
		nvgRestore(vg);
	}

	void onMouseDown(EventMouseDown &e) override {
		if (e.button != 0) {
			return;
		}
		Menu *menu = gScene->createMenu();

		menu->addChild(construct<XFXWavetableDisplayItem>(&MenuItem::text, wavetable_menu_names[0], &XFXWavetableDisplayItem::module, module, &XFXWavetableDisplayItem::wavetable, 0));
		menu->addChild(construct<XFXWavetableDisplayItem>(&MenuItem::text, wavetable_menu_names[1], &XFXWavetableDisplayItem::module, module, &XFXWavetableDisplayItem::wavetable, 1));
		menu->addChild(construct<DigitalMenu>(&MenuItem::text, "Digital", &DigitalMenu::module, module));
		menu->addChild(construct<ExodeMenu>(&MenuItem::text, "Exode", &ExodeMenu::module, module));
		menu->addChild(construct<FMMenu>(&MenuItem::text, "FM", &FMMenu::module, module));
		menu->addChild(construct<ModernMenu>(&MenuItem::text, "Modern", &ModernMenu::module, module));
		menu->addChild(construct<PDMenu>(&MenuItem::text, "PD", &PDMenu::module, module));
		menu->addChild(construct<SyncMenu>(&MenuItem::text, "Sync", &SyncMenu::module, module));
		menu->addChild(construct<SineMenu>(&MenuItem::text, "Sine", &SineMenu::module, module));
		menu->addChild(construct<XFXWavetableDisplayItem>(&MenuItem::text, wavetable_menu_names[48], &XFXWavetableDisplayItem::module, module, &XFXWavetableDisplayItem::wavetable, 48));
		menu->addChild(construct<XFXWavetableDisplayItem>(&MenuItem::text, wavetable_menu_names[49], &XFXWavetableDisplayItem::module, module, &XFXWavetableDisplayItem::wavetable, 49));
		menu->addChild(construct<VSWavesMenu>(&MenuItem::text, "VS Waves", &VSWavesMenu::module, module));
		menu->addChild(construct<XTableMenu>(&MenuItem::text, "XTable", &XTableMenu::module, module));
	
		e.target = this;
		e.consumed = true;
	}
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

	module->plugin_path = plugin->path;
	module->loadWavetable();

	{
		SVGPanel *panel = new SVGPanel();
		panel->box.size = box.size;
		panel->setBackground(SVG::load(assetPlugin(plugin, "res/XFXWavePanel.svg")));
		addChild(panel);
	}

	{
		XFXWavetableDisplay *display = new XFXWavetableDisplay();
		display->box.pos = Vec(20, 57);
		display->box.size = Vec(185, 70);
		display->module = module;
		addChild(display);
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
