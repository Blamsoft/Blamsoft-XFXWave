#include "XFXWave.hpp"
#define DR_WAV_IMPLEMENTATION
#include "dr_wav.h"
#include "kiss_fftr.h"
#include "types.h"
#include "simd.h"
#include "properties.h"
#include "circular_mono.h"
#include "circular.h"
#include "oversample.h"
#include "sin.h"
#include "tanh.h"
#include "complex.h"
#include "wavetables.h"
#include "oscillators.h"

#define NUM_MOD_MODES 26
#define NUM_WAVETABLES 70
#define WAVETABLE_FRAME_SIZE 2048
#define WAVETABLE_NUM_FRAMES 256
#define UPDATE_DIVIDER 1024

#define my_fabs(a) (((a) < 0) ? -(a) : (a)) 

static const char *wavetable_files[] = {
    "Basic Waves.wav",
    "Basic PWM 1 to 99.wav",
	"Basic PWM 5 to 95.wav",
	"Basic PWM 10 to 90.wav",
	"Basic PWM 15 to 85.wav",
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
	float magnitudes[NUM_GUI_HARMONICS];
	float phases[NUM_GUI_HARMONICS];
};

struct XFXWaveModule : Module {
	enum ParamIds {
		POSITION_PARAM,
		NOISE_PARAM,
		DENSITY_PARAM,
		DETUNE_PARAM,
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
		FM_PARAM,
		POSITION_TRIM_PARAM,
		MOD1_AMOUNT_TRIM_PARAM,
		MOD2_AMOUNT_TRIM_PARAM,
		MOD3_AMOUNT_TRIM_PARAM,
		NUM_PARAMS
	};
	enum InputIds {
		POSITION_INPUT,
		NOISE_INPUT,
		MOD1_AMOUNT_INPUT,
		MOD2_AMOUNT_INPUT,
		MOD3_AMOUNT_INPUT,
		PITCH_INPUT,
		FM_INPUT,
		WAVETABLE_INPUT,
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
	int current_wavetable;
	std::string plugin_path;
	float wavetable_data[WAVETABLE_NUM_FRAMES*WAVETABLE_FRAME_SIZE];
	float display_waveform[WAVETABLE_FRAME_SIZE];
	kiss_fftr_cfg fft_cfg;
	kiss_fftr_cfg ifft_cfg;
	data_t *properties;
	data_t *properties_prev;
	wavetables_t *wavetables;
	oscillators_t *oscillators;
	oscillators_t *oscillators_prev;
	int my_counter;
	int osc1_unison_density_value_prev;
	float cross_fade_counter;
	float cross_fade_increment;
	bool cross_fade;
	
	XFXWaveModule() : Module(NUM_PARAMS, NUM_INPUTS, NUM_OUTPUTS, NUM_LIGHTS) {
		settings.wavetable = 0;
		current_wavetable = 0;

		settings.mod1_mode = 0;
		settings.mod2_mode = 0;
		settings.mod3_mode = 0;

		fft_cfg = kiss_fftr_alloc(WAVETABLE_FRAME_SIZE, false, 0, 0);
		ifft_cfg = kiss_fftr_alloc(WAVETABLE_FRAME_SIZE, true, 0, 0);

		properties = new data_t();
		properties->osc1_mix = 0.0;
		properties_prev = new data_t();
		properties->osc1_mix = 1.0;
		wavetables = new wavetables_t(properties);
		oscillators = new oscillators_t(properties, wavetables, 0);
		oscillators_prev = new oscillators_t(properties_prev, wavetables, 0);

		my_counter = UPDATE_DIVIDER;

		for (int i = 0; i < WAVETABLE_NUM_FRAMES*WAVETABLE_FRAME_SIZE; i++) {
			wavetable_data[i] = 0.0;
		}
		for (int i = 0; i < WAVETABLE_FRAME_SIZE; i++) {
			display_waveform[i] = 0.0;
		}
		wavetables->raw_waveforms[OSC1] = wavetable_data;
		wavetables->wavetable_select[OSC1]++;
		wavetables->reload[0][OSC1] = true;

		for (int i = 0; i < NUM_GUI_HARMONICS; i++) {
			if (i == 0) {
            	settings.magnitudes[i] = 1.0;
			}
			else {
				settings.magnitudes[i] = 0.0;
			}
            settings.phases[i] = 0.0;
        }

		for (int i = 0; i < NUM_PARAMS; i++) {
			params[i].value = 0.0;
		}

		for (int i = 0; i < NUM_INPUTS; i++) {
			inputs[i].value = 0.0;
		}

		for (int i = 0; i < NUM_OUTPUTS; i++) {
			outputs[i].value = 0.0;
		}

		osc1_unison_density_value_prev = 1;
		cross_fade_counter = 0;
		cross_fade_increment = 250;
		cross_fade = false;
	}

	~XFXWaveModule() {
		free(fft_cfg);
		free(ifft_cfg);

		delete oscillators;
		delete oscillators_prev;
		delete wavetables;
		delete properties;
		delete properties_prev;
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
		for (int i = 0; i < NUM_GUI_HARMONICS; i++) {
			char buffer[13];
			json_t *magnitudeJ = json_real(settings.magnitudes[i]);
			sprintf(buffer, "magnitude_%d", i);
			json_object_set_new(rootJ, buffer, magnitudeJ);
			json_t *phaseJ = json_real(settings.phases[i]);
			sprintf(buffer, "phase_%d", i);
			json_object_set_new(rootJ, buffer, phaseJ);
		}
		return rootJ;
	}

	void fromJson(json_t *rootJ) override {
		json_t *wavetableJ = json_object_get(rootJ, "wavetable");
		if (wavetableJ) {
			settings.wavetable = json_integer_value(wavetableJ);
			loadWavetable(settings.wavetable);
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
		for (int i = 0; i < NUM_GUI_HARMONICS; i++) {
			char buffer[13];
			sprintf(buffer, "magnitude_%d", i);
			json_t *magnitudeJ = json_object_get(rootJ, buffer);
			if (magnitudeJ) {
				settings.magnitudes[i] = json_real_value(magnitudeJ);
			}
			sprintf(buffer, "phase_%d", i);
			json_t *phaseJ = json_object_get(rootJ, buffer);
			if (phaseJ) {
				settings.phases[i] = json_real_value(phaseJ);
			}
		}
	}

	void randomize() override {
		settings.wavetable = rand() % NUM_WAVETABLES;
		loadWavetable(settings.wavetable);
		settings.mod1_mode = rand() % NUM_MOD_MODES;
		settings.mod2_mode = rand() % NUM_MOD_MODES;
		settings.mod3_mode = rand() % NUM_MOD_MODES;
		for (int i = 0; i < NUM_GUI_HARMONICS; i++) {
			settings.magnitudes[i] = (float)rand()/RAND_MAX;
			settings.phases[i] = (float)rand()/RAND_MAX;
		}
	}

	void reset() override {
		settings.wavetable = 0;
		loadWavetable(settings.wavetable);
		settings.mod1_mode = 0;
		settings.mod2_mode = 0;
		settings.mod3_mode = 0;
		for (int i = 0; i < NUM_GUI_HARMONICS; i++) {
			if (i == 0) {
				settings.magnitudes[i] = 1.0;
			}
			else {
				settings.magnitudes[i] = 0.0;
			}
			settings.phases[i] = 0.0;
		}
	}
	
	void loadWavetable(int wavetable);
	void step() override;
};

void XFXWaveModule::loadWavetable(int wavetable) {
	unsigned int channels;
	unsigned int sample_rate;
	drwav_uint64 total_sample_count;
	std::string wavetable_path = plugin_path + "/res/" + wavetable_files[wavetable];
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
	if (wavetable != 64 && wavetable != 65 && wavetable != 66) {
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
	wavetables->raw_waveforms[OSC1] = wavetable_data;
	wavetables->wavetable_select[OSC1]++;
	wavetables->reload[0][OSC1] = true;

	current_wavetable = wavetable;
}

void XFXWaveModule::step() {
	properties->version = 1;
	properties->table_size = 2;
	properties->system_sample_rate = engineGetSampleRate();
	properties->master_tune_value = 440;

	int wavetable_with_mod = settings.wavetable;
 	wavetable_with_mod += (int)(0.1*(NUM_WAVETABLES-1)*inputs[WAVETABLE_INPUT].value + 0.5f);
	if (wavetable_with_mod < 0) {
		wavetable_with_mod = 0;
	}
	else if (wavetable_with_mod > NUM_WAVETABLES-1) {
		wavetable_with_mod = NUM_WAVETABLES-1;
	}

	if (wavetable_with_mod != current_wavetable) {
		loadWavetable(wavetable_with_mod);
	}

	properties->osc1_wavetable_position_with_cv = params[POSITION_PARAM].value;
	properties->osc1_wavetable_position_with_cv += 0.1*(-1.0f + 2.0f*params[POSITION_TRIM_PARAM].value)*inputs[POSITION_INPUT].value;
	properties->osc1_wavetable_position_with_cv = clamp(properties->osc1_wavetable_position_with_cv, 0.0f, 1.0f);

	properties->osc1_unison_density_value = params[DENSITY_PARAM].value;
	properties->osc1_unison_detune = params[DETUNE_PARAM].value;
	properties->osc1_unison_spread = params[SPREAD_PARAM].value;
	properties->osc1_unison_blend = 1.0f;
	properties->osc1_kbd = 1.0f;
	properties->osc1_octave_value = params[OCTAVE_PARAM].value;
	properties->osc1_semi_value = params[SEMI_PARAM].value;
	properties->osc1_fine = params[FINE_PARAM].value;
	properties->osc1_noise = params[NOISE_PARAM].value;
	properties->osc1_pan = 0.5f;
	properties->osc1_mix = params[LEVEL_PARAM].value;

	properties->osc1_mod1_select = settings.mod1_mode;
	properties->osc1_mod2_select = settings.mod2_mode;
	properties->osc1_mod3_select = settings.mod3_mode;

	properties->osc1_mod1_amount_with_cv = params[MOD1_AMOUNT_PARAM].value;
	properties->osc1_mod1_amount_with_cv += 0.1*(-1.0f + 2.0f*params[MOD1_AMOUNT_TRIM_PARAM].value)*inputs[MOD1_AMOUNT_INPUT].value;
	properties->osc1_mod1_amount_with_cv = clamp(properties->osc1_mod1_amount_with_cv, 0.0f, 1.0f);

	properties->osc1_mod2_amount_with_cv = params[MOD2_AMOUNT_PARAM].value;
	properties->osc1_mod2_amount_with_cv += 0.1*(-1.0f + 2.0f*params[MOD2_AMOUNT_TRIM_PARAM].value)*inputs[MOD2_AMOUNT_INPUT].value;
	properties->osc1_mod2_amount_with_cv = clamp(properties->osc1_mod2_amount_with_cv, 0.0f, 1.0f);

	properties->osc1_mod3_amount_with_cv = params[MOD3_AMOUNT_PARAM].value;
	properties->osc1_mod3_amount_with_cv += 0.1*(-1.0f + 2.0f*params[MOD3_AMOUNT_TRIM_PARAM].value)*inputs[MOD3_AMOUNT_INPUT].value;
	properties->osc1_mod3_amount_with_cv = clamp(properties->osc1_mod3_amount_with_cv, 0.0f, 1.0f);

	properties->osc1_mod1_post = params[MOD1_POST_PARAM].value;
	properties->osc1_mod2_post = params[MOD2_POST_PARAM].value;
	properties->osc1_mod3_post = params[MOD3_POST_PARAM].value;

	((data_t *const)properties)->tick(1);

	if (properties->osc1_unison_density_value != osc1_unison_density_value_prev) {
		oscillators_t *swap = oscillators_prev;
		oscillators_prev = oscillators;
		oscillators = swap;
		oscillators->properties = properties;
		oscillators_prev->properties = properties_prev;
		properties_prev->copy(properties);
		properties_prev->osc1_unison_density_value = osc1_unison_density_value_prev;
		osc1_unison_density_value_prev = properties->osc1_unison_density_value;
		// Start cross fade
		cross_fade = true;
		cross_fade_counter = 0.0;
		my_counter = UPDATE_DIVIDER;
	}

	float4x32 output[2];
	output[0] = zeros;
	output[1] = zeros;
	float midi_nums[] = {(float)(60 + 12.0*inputs[PITCH_INPUT].value), 60, 60, 60};
	oscillators->tick(output, midi_nums, 2*params[FM_PARAM].value*inputs[FM_INPUT].value, inputs[FM_INPUT].active, my_counter);

	if (cross_fade) {
		float4x32 output_prev[2];
		output_prev[0] = zeros;
		output_prev[1] = zeros;
		oscillators_prev->tick(output_prev, midi_nums, 2*params[FM_PARAM].value*inputs[FM_INPUT].value, inputs[FM_INPUT].active, my_counter);

		float cross_fader = (float)cross_fade_counter/properties->system_sample_rate;
		float4x32 cross_fader_vec = {cross_fader, cross_fader, cross_fader, cross_fader};
		output[0] = cross_fader_vec*output[0] + (ones-cross_fader_vec)*output_prev[0];
		output[1] = cross_fader_vec*output[1] + (ones-cross_fader_vec)*output_prev[1];

		if (cross_fade_counter < properties->system_sample_rate) {
        	cross_fade_counter += cross_fade_increment;
        }
		if (cross_fade_counter >= properties->system_sample_rate) {
            cross_fade = false;
        }
	}

	if (my_counter == UPDATE_DIVIDER) {
		int osc1_mod1_amount_with_cv = (int)(MOD_AMT_MAX*properties->osc1_mod1_amount_with_cv + 0.5f);
		int osc1_mod2_amount_with_cv = (int)(MOD_AMT_MAX*properties->osc1_mod2_amount_with_cv + 0.5f);
		int osc1_mod3_amount_with_cv = (int)(MOD_AMT_MAX*properties->osc1_mod3_amount_with_cv + 0.5f);
		wavetables->update_current_processed_waveform(0, OSC1, properties->osc1_wavetable_position_with_cv_value-1, properties->osc1_mod1_select, properties->osc1_mod2_select, properties->osc1_mod3_select, osc1_mod1_amount_with_cv, osc1_mod2_amount_with_cv, osc1_mod3_amount_with_cv);
    	for (int i = 0; i < WAVETABLE_FRAME_SIZE; i++) {
			display_waveform[i] = wavetables->current_processed_waveform[0][OSC1][i];
		}
		wavetables->decrement_use_counters();
		wavetables->load_gui_harmonics(OSC1, settings.magnitudes, settings.phases);
		my_counter = 0;
    }
	my_counter++;

	outputs[OUT1_OUTPUT].value = 13*output[0][OSC1];
	outputs[OUT2_OUTPUT].value = 13*output[1][OSC1];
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

struct XFXWaveSmallestKnob : SVGKnob {
    XFXWaveSmallestKnob() {
        box.size = Vec(36, 36);
        minAngle = -0.75*M_PI;
        maxAngle = 0.75*M_PI;
        setSVG(SVG::load(assetPlugin(plugin, "res/XFXWaveSmallestKnob.svg")));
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
	"PWM 1-99",
	"PWM 5-95",
	"PWM 10-90",
	"PWM 15-85",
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
		module->loadWavetable(module->settings.wavetable);
	}

	void step() override {
		rightText = (module->settings.wavetable == wavetable) ? "✔" : "";
		MenuItem::step();
	}
};

struct PWMMenu : MenuItem {
	XFXWaveModule *module;

	Menu *createChildMenu() override {
		Menu *menu = new Menu();
		for (int i = 1; i < 5; i++) {
			menu->addChild(construct<XFXWavetableDisplayItem>(&MenuItem::text, wavetable_menu_names[i], &XFXWavetableDisplayItem::module, module, &XFXWavetableDisplayItem::wavetable, i));
		}
		return menu;
	}
};

struct DigitalMenu : MenuItem {
	XFXWaveModule *module;

	Menu *createChildMenu() override {
		Menu *menu = new Menu();
		for (int i = 5; i < 11; i++) {
			menu->addChild(construct<XFXWavetableDisplayItem>(&MenuItem::text, wavetable_menu_names[i], &XFXWavetableDisplayItem::module, module, &XFXWavetableDisplayItem::wavetable, i));
		}
		return menu;
	}
};

struct ExodeMenu : MenuItem {
	XFXWaveModule *module;

	Menu *createChildMenu() override {
		Menu *menu = new Menu();
		for (int i = 11; i < 22; i++) {
			menu->addChild(construct<XFXWavetableDisplayItem>(&MenuItem::text, wavetable_menu_names[i], &XFXWavetableDisplayItem::module, module, &XFXWavetableDisplayItem::wavetable, i));
		}
		return menu;
	}
};

struct FMMenu : MenuItem {
	XFXWaveModule *module;

	Menu *createChildMenu() override {
		Menu *menu = new Menu();
		for (int i = 22; i < 24; i++) {
			menu->addChild(construct<XFXWavetableDisplayItem>(&MenuItem::text, wavetable_menu_names[i], &XFXWavetableDisplayItem::module, module, &XFXWavetableDisplayItem::wavetable, i));
		}
		return menu;
	}
};

struct ModernMenu : MenuItem {
	XFXWaveModule *module;

	Menu *createChildMenu() override {
		Menu *menu = new Menu();
		for (int i = 24; i < 32; i++) {
			menu->addChild(construct<XFXWavetableDisplayItem>(&MenuItem::text, wavetable_menu_names[i], &XFXWavetableDisplayItem::module, module, &XFXWavetableDisplayItem::wavetable, i));
		}
		return menu;
	}
};

struct PDMenu : MenuItem {
	XFXWaveModule *module;

	Menu *createChildMenu() override {
		Menu *menu = new Menu();
		for (int i = 32; i < 40; i++) {
			menu->addChild(construct<XFXWavetableDisplayItem>(&MenuItem::text, wavetable_menu_names[i], &XFXWavetableDisplayItem::module, module, &XFXWavetableDisplayItem::wavetable, i));
		}
		return menu;
	}
};

struct SyncMenu : MenuItem {
	XFXWaveModule *module;

	Menu *createChildMenu() override {
		Menu *menu = new Menu();
		for (int i = 40; i < 43; i++) {
			menu->addChild(construct<XFXWavetableDisplayItem>(&MenuItem::text, wavetable_menu_names[i], &XFXWavetableDisplayItem::module, module, &XFXWavetableDisplayItem::wavetable, i));
		}
		return menu;
	}
};

struct SineMenu : MenuItem {
	XFXWaveModule *module;

	Menu *createChildMenu() override {
		Menu *menu = new Menu();
		for (int i = 43; i < 51; i++) {
			menu->addChild(construct<XFXWavetableDisplayItem>(&MenuItem::text, wavetable_menu_names[i], &XFXWavetableDisplayItem::module, module, &XFXWavetableDisplayItem::wavetable, i));
		}
		return menu;
	}
};

struct VSWavesMenu : MenuItem {
	XFXWaveModule *module;

	Menu *createChildMenu() override {
		Menu *menu = new Menu();
		for (int i = 53; i < 56; i++) {
			menu->addChild(construct<XFXWavetableDisplayItem>(&MenuItem::text, wavetable_menu_names[i], &XFXWavetableDisplayItem::module, module, &XFXWavetableDisplayItem::wavetable, i));
		}
		return menu;
	}
};

struct XTableMenu : MenuItem {
	XFXWaveModule *module;

	Menu *createChildMenu() override {
		Menu *menu = new Menu();
		for (int i = 56; i < 70; i++) {
			menu->addChild(construct<XFXWavetableDisplayItem>(&MenuItem::text, wavetable_menu_names[i], &XFXWavetableDisplayItem::module, module, &XFXWavetableDisplayItem::wavetable, i));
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
		nvgText(vg, textPos.x, textPos.y, wavetable_menu_names[module->current_wavetable], NULL);

		drawZeroLine(vg);
		drawTopLine(vg);
		drawVerticalLine(vg);
		drawWaveform(vg, module->display_waveform);
	}

	void drawZeroLine(NVGcontext *vg) {
		nvgSave(vg);
		nvgStrokeColor(vg, nvgRGB(0x22, 0x22, 0x22));
		Rect b = Rect(Vec(2, 19), box.size.minus(Vec(4, 19)));
		nvgScissor(vg, b.pos.x, b.pos.y-2, b.size.x, b.size.y+4);
		nvgBeginPath(vg);
		Vec p;
		p.x = b.pos.x;
		p.y = b.pos.y + b.size.y/2.0;
		nvgMoveTo(vg, p.x, p.y);
		p.x = b.pos.x + b.size.x;
		nvgLineTo(vg, p.x, p.y);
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
		Rect b = Rect(Vec(2, 18), box.size.minus(Vec(4, 21)));
		nvgScissor(vg, b.pos.x, b.pos.y-2, b.size.x, b.size.y+4);
		nvgBeginPath(vg);
		Vec p;
		p.x = b.pos.x;
		p.y = b.pos.y;
		nvgMoveTo(vg, p.x, p.y);
		p.x = b.pos.x + b.size.x;
		nvgLineTo(vg, p.x, p.y);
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
		nvgStrokeColor(vg, nvgRGB(0x22, 0x22, 0x22));
		Rect b = Rect(Vec(2, 19), box.size.minus(Vec(4, 21)));
		nvgScissor(vg, b.pos.x, b.pos.y-2, b.size.x, b.size.y+4);
		nvgBeginPath(vg);
		Vec p;
		p.x = b.pos.x + 0.5*b.size.x;
		p.y = b.pos.y;
		nvgMoveTo(vg, p.x, p.y);
		p.y = b.pos.y + b.size.y;
		nvgLineTo(vg, p.x, p.y);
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
		Rect b = Rect(Vec(2, 21), box.size.minus(Vec(5, 23)));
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
		menu->addChild(construct<PWMMenu>(&MenuItem::text, "PWM", &PWMMenu::module, module));
		menu->addChild(construct<DigitalMenu>(&MenuItem::text, "Digital", &DigitalMenu::module, module));
		menu->addChild(construct<ExodeMenu>(&MenuItem::text, "Exode", &ExodeMenu::module, module));
		menu->addChild(construct<FMMenu>(&MenuItem::text, "FM", &FMMenu::module, module));
		menu->addChild(construct<ModernMenu>(&MenuItem::text, "Modern", &ModernMenu::module, module));
		menu->addChild(construct<PDMenu>(&MenuItem::text, "PD", &PDMenu::module, module));
		menu->addChild(construct<SyncMenu>(&MenuItem::text, "Sync", &SyncMenu::module, module));
		menu->addChild(construct<SineMenu>(&MenuItem::text, "Sine", &SineMenu::module, module));
		menu->addChild(construct<XFXWavetableDisplayItem>(&MenuItem::text, wavetable_menu_names[51], &XFXWavetableDisplayItem::module, module, &XFXWavetableDisplayItem::wavetable, 51));
		menu->addChild(construct<XFXWavetableDisplayItem>(&MenuItem::text, wavetable_menu_names[52], &XFXWavetableDisplayItem::module, module, &XFXWavetableDisplayItem::wavetable, 52));
		menu->addChild(construct<VSWavesMenu>(&MenuItem::text, "VS Waves", &VSWavesMenu::module, module));
		menu->addChild(construct<XTableMenu>(&MenuItem::text, "XTable", &XTableMenu::module, module));
	
		e.target = this;
		e.consumed = true;
	}
};

struct XFXModDisplayItem : MenuItem {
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

struct XFXModDisplay : OpaqueWidget {
	XFXWaveModule *module;
	std::shared_ptr<Font> font;
	int mod_num;

	XFXModDisplay() {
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
			menu->addChild(construct<XFXModDisplayItem>(&MenuItem::text, mod_menu_names[i], &XFXModDisplayItem::module, module, &XFXModDisplayItem::mod_num, mod_num, &XFXModDisplayItem::num, i));
		}
		
		e.target = this;
		e.consumed = true;
	}
};

#define MOUSE_NOT_DOWN 0
#define MOUSE_MAGNITUDES_DOWN 1
#define MOUSE_PHASES_DOWN 2

struct XFXHarmonicsDisplay : OpaqueWidget {
	XFXWaveModule *module;
	std::shared_ptr<Font> font;
	int mouseDown;
	Vec mousePos;

	XFXHarmonicsDisplay() {
		font = Font::load(assetPlugin(plugin, "res/Segment14.ttf"));
		mouseDown = false;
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

		drawOctaves(vg);
		drawZeroLine(vg);
		drawBars(vg);
	}

	void drawZeroLine(NVGcontext *vg) {
		nvgSave(vg);
		nvgStrokeColor(vg, nvgRGB(0x00, 0xaa, 0xb7));
		Rect b = Rect(Vec(2, 19), box.size.minus(Vec(4, 22)));
		nvgScissor(vg, b.pos.x, b.pos.y-2, b.size.x, b.size.y+4);
		nvgBeginPath(vg);
		Vec p;
		p.x = 15;
		p.y = box.size.y/1.75;
		nvgMoveTo(vg, p.x, p.y);
		p.x = (box.size.x-30)+15;
		nvgLineTo(vg, p.x, p.y);
		nvgLineCap(vg, NVG_ROUND);
		nvgMiterLimit(vg, 2.0);
		nvgStrokeWidth(vg, 0.5);
		nvgGlobalCompositeOperation(vg, NVG_LIGHTER);
		nvgStroke(vg);
		nvgResetScissor(vg);
		nvgRestore(vg);
	}

	void drawOctaves(NVGcontext *vg) {
		nvgSave(vg);
		Rect b = Rect(Vec(2, 2), box.size.minus(Vec(4, 4)));
		nvgScissor(vg, b.pos.x, b.pos.y-2, b.size.x, b.size.y+4);
		nvgBeginPath(vg);
		for (int i = 0; i < NUM_GUI_HARMONICS; i++) {
			if (i == 0 || i == 1 || i == 3 || i == 7 || i == 15) {
				float x, y;
				x = (float)i/NUM_GUI_HARMONICS;
				y = 1.0;
				nvgRect(vg, x*(box.size.x-30)+15, box.size.y/1.75 - 0.75*y*box.size.y/1.75, (box.size.x-30)/NUM_GUI_HARMONICS, 0.75*y*box.size.y/1.75);
				nvgRect(vg, x*(box.size.x-30)+15, box.size.y/1.75, (box.size.x-30)/NUM_GUI_HARMONICS, 0.66*y*box.size.y/2.33);
			}
		}
		NVGcolor fillColor = nvgRGB(0x44, 0x44, 0x44);
		nvgFillColor(vg, fillColor);
		nvgFill(vg);
		nvgResetScissor(vg);
		nvgRestore(vg);
	}

	void drawBars(NVGcontext *vg) {
		nvgSave(vg);
		Rect b = Rect(Vec(2, 2), box.size.minus(Vec(4, 4)));
		nvgScissor(vg, b.pos.x, b.pos.y-2, b.size.x, b.size.y+4);
		nvgBeginPath(vg);
		for (int i = 0; i < NUM_GUI_HARMONICS; i++) {
			float x, y;
			x = (float)i/NUM_GUI_HARMONICS;
			float magnitude = module->settings.magnitudes[i];
			magnitude = 20*log10f(magnitude);
			magnitude += 40;
			if (magnitude < 0) {
				magnitude = 0;
			}
			magnitude /= 40;
			y = magnitude;
			nvgRect(vg, x*(box.size.x-30)+15, box.size.y/1.75 - 0.75*y*box.size.y/1.75, (box.size.x-30)/NUM_GUI_HARMONICS, 0.75*y*box.size.y/1.75);
			y = module->settings.phases[i];
			nvgRect(vg, x*(box.size.x-30)+15, box.size.y/1.75, (box.size.x-30)/NUM_GUI_HARMONICS, 0.66*y*box.size.y/2.33);
		}
		NVGcolor fillColor = nvgRGB(0x00, 0xaa, 0xb7);
		nvgFillColor(vg, fillColor);
		nvgFill(vg);
		nvgResetScissor(vg);
		nvgRestore(vg);
	}

	void update(Vec pos) {
		int num = 0;
		for (int i = 0; i < NUM_GUI_HARMONICS; i++) {
			float x = (float)i/NUM_GUI_HARMONICS;
			num = i;
			if (pos.x > x*(box.size.x-30)+15 && pos.x < x*(box.size.x-30)+15 + (box.size.x-30)/NUM_GUI_HARMONICS) {
				break;
			}
		}
		if (pos.x <= 15) {
			num = 0;
		}
		if (mouseDown == MOUSE_MAGNITUDES_DOWN) {
			float magnitude = (box.size.y/1.75 - pos.y)/(0.7*box.size.y/1.75);
			if (magnitude <= 0) {
				module->settings.magnitudes[num] = 0;
			}
			else {
				magnitude *= 40;
				magnitude -= 40;
				magnitude /= 20;
				magnitude = powf(10, magnitude);
				module->settings.magnitudes[num] = magnitude;
			}
			if (module->settings.magnitudes[num] > 1.0) {
				module->settings.magnitudes[num] = 1.0;
			}
			else if (module->settings.magnitudes[num] < 0.0) {
				module->settings.magnitudes[num] = 0.0;
			}
		}
		else if (mouseDown == MOUSE_PHASES_DOWN) {
			module->settings.phases[num] = (pos.y - box.size.y/1.75)/(0.7*box.size.y/2.33);
			if (module->settings.phases[num] > 1.0) {
				module->settings.phases[num] = 1.0;
			}
			else if (module->settings.phases[num] < 0.0) {
				module->settings.phases[num] = 0.0;
			}
		}
	}

	void onMouseDown(EventMouseDown &e) override {
		if (e.button != 0) {
			return;
		}
		if (e.pos.y < box.size.y/1.75) {
			mouseDown = MOUSE_MAGNITUDES_DOWN;
		}
		else {
			mouseDown = MOUSE_PHASES_DOWN;
		}
		update(e.pos);
		mousePos = e.pos;
		e.target = this;
		e.consumed = true;
	}

	void onMouseUp(EventMouseUp &e) override {
		mouseDown = MOUSE_NOT_DOWN;
		e.target = this;
		e.consumed = true;
	}

	void onMouseMove(EventMouseMove &e) override {
		if (mouseDown) {
			Vec newMousePos = e.pos;
			for (int i = 0; i < box.size.x; i++) {
				Vec linearMousePos;
				linearMousePos.x = newMousePos.x + ((float)i/box.size.x)*(newMousePos.x - mousePos.x);
				linearMousePos.y = newMousePos.y + ((float)i/box.size.x)*(newMousePos.y - mousePos.y);
				update(linearMousePos);
			}
			mousePos = e.pos;
		}
		e.target = this;
		e.consumed = true;
	}

	void onMouseLeave(EventMouseLeave &e) override {
		mouseDown = MOUSE_NOT_DOWN;
		e.consumed = true;
	}

};

struct XFXResetHarmonicsDisplayItem : MenuItem {
	XFXWaveModule *module;

	void onAction(EventAction &e) override {
		for (int i = 0; i < NUM_GUI_HARMONICS; i++) {
			if (i == 0) {
				module->settings.magnitudes[i] = 1.0;
			}
			else {
				module->settings.magnitudes[i] = 0.0;
			}
			module->settings.phases[i] = 0.0;
		}
	}

	void step() override {
		MenuItem::step();
	}
};

struct XFXWaveModuleWidget : ModuleWidget {
	XFXWaveModuleWidget(XFXWaveModule *module) : ModuleWidget(module) {
		box.size = Vec(26*RACK_GRID_WIDTH, RACK_GRID_HEIGHT);

		module->plugin_path = plugin->path;
		module->loadWavetable(module->settings.wavetable);

		{
			SVGPanel *panel = new SVGPanel();
			panel->box.size = box.size;
			panel->setBackground(SVG::load(assetPlugin(plugin, "res/XFXWavePanel.svg")));
			addChild(panel);
		}

		{
			XFXWavetableDisplay *display = new XFXWavetableDisplay();
			display->box.pos = Vec(20, 56);
			display->box.size = Vec(185, 76);
			display->module = module;
			addChild(display);
		}

		{
			XFXModDisplay *display = new XFXModDisplay();
			display->box.pos = Vec(267, 64.5);
			display->box.size = Vec(72, 22);
			display->module = module;
			display->mod_num = 1;
			addChild(display);
		}

		{
			XFXModDisplay *display = new XFXModDisplay();
			display->box.pos = Vec(267, 152);
			display->box.size = Vec(72, 22);
			display->module = module;
			display->mod_num = 2;
			addChild(display);
		}

		{
			XFXModDisplay *display = new XFXModDisplay();
			display->box.pos = Vec(267, 240);
			display->box.size = Vec(72, 22);
			display->module = module;
			display->mod_num = 3;
			addChild(display);
		}

		{
			XFXHarmonicsDisplay *display = new XFXHarmonicsDisplay();
			display->box.pos = Vec(10, 246.3);
			display->box.size = Vec(205, 106);
			display->module = module;
			addChild(display);
		}

		addChild(Widget::create<ScrewSilver>(Vec(RACK_GRID_WIDTH, 0)));
		addChild(Widget::create<ScrewSilver>(Vec(box.size.x - 2 * RACK_GRID_WIDTH, 0)));
		addChild(Widget::create<ScrewSilver>(Vec(RACK_GRID_WIDTH, RACK_GRID_HEIGHT - RACK_GRID_WIDTH)));
		addChild(Widget::create<ScrewSilver>(Vec(box.size.x - 2 * RACK_GRID_WIDTH, RACK_GRID_HEIGHT - RACK_GRID_WIDTH)));

		addInput(Port::create<XFXWavePort>(Vec(60 - 11.635, 38.0 - 10.08), Port::INPUT, module, XFXWaveModule::WAVETABLE_INPUT));

		addParam(ParamWidget::create<XFXWaveLargeKnob>(Vec(60 - 39.74/2, 174.5 - 39.74/2), module, XFXWaveModule::POSITION_PARAM, 0.0, 1.0, 0.0));
		addInput(Port::create<XFXWavePort>(Vec(60 - 11.635, 215.5 - 10.08), Port::INPUT, module, XFXWaveModule::POSITION_INPUT));
		addParam(ParamWidget::create<XFXWaveSmallestKnob>(Vec(32 - 20/2, 215.5 - 20/2), module, XFXWaveModule::POSITION_TRIM_PARAM, 0.0, 1.0, 0.5));

		addParam(ParamWidget::create<XFXWaveSmallKnob>(Vec(120 - 39.74/2, 167.5 - 25.78/2), module, XFXWaveModule::NOISE_PARAM, 0.0, 1.0, 0.0));
		addParam(ParamWidget::create<XFXWaveSmallKnob>(Vec(120 - 39.74/2, 219.5 - 25.78/2), module, XFXWaveModule::DETUNE_PARAM, 0.0, 1.0, 0.5));

		addParam(ParamWidget::create<XFXWaveSmallSnapKnob>(Vec(169 - 25.78/2, 167.5 - 25.78/2), module, XFXWaveModule::DENSITY_PARAM, 1.0, 8.0, 1.0));
		addParam(ParamWidget::create<XFXWaveSmallKnob>(Vec(169 - 25.78/2, 219.5 - 25.78/2), module, XFXWaveModule::SPREAD_PARAM, 0.0, 1.0, 0.5));

		addParam(ParamWidget::create<XFXWaveLargeSnapKnob>(Vec(236 - 39.74/2, 89 + 0.0*(283 - 89) - 39.74/2), module, XFXWaveModule::OCTAVE_PARAM, -3.0, 3.0, 0.0));
		addParam(ParamWidget::create<XFXWaveLargeSnapKnob>(Vec(236 - 39.74/2, 89 + 0.33*(283 - 89) - 39.74/2), module, XFXWaveModule::SEMI_PARAM, -11.0, 11.0, 0.0));
		addParam(ParamWidget::create<XFXWaveLargeKnob>(Vec(236 - 39.74/2, 89 + 0.66*(283 - 89) - 39.74/2), module, XFXWaveModule::FINE_PARAM, 0.0, 1.0, 0.5));
		addParam(ParamWidget::create<XFXWaveLargeKnob>(Vec(236 - 39.74/2, 89 + 1.0*(283 - 89)  - 39.74/2), module, XFXWaveModule::LEVEL_PARAM, 0.0, 1.0, 0.7));

		addParam(ParamWidget::create<XFXWaveSmallKnob>(Vec(287 - 25.78/2, 108.5 - 25.78/2), module, XFXWaveModule::MOD1_AMOUNT_PARAM, 0.0, 1.0, 0.0));
		addInput(Port::create<XFXWavePort>(Vec(319 - 11.635, 108.5 - 10.08), Port::INPUT, module, XFXWaveModule::MOD1_AMOUNT_INPUT));
		addParam(ParamWidget::create<XFXWaveSmallestKnob>(Vec(348 - 20/2, 108.5 - 20/2), module, XFXWaveModule::MOD1_AMOUNT_TRIM_PARAM, 0.0, 1.0, 0.5));
		addParam(ParamWidget::create<XFXWaveSwitch>(Vec(357 - 12.13/2, 74.5 - 20.56/2), module, XFXWaveModule::MOD1_POST_PARAM, 0.0, 1.0, 0.0));

		addParam(ParamWidget::create<XFXWaveSmallKnob>(Vec(287 - 25.78/2, 196.5 - 25.78/2), module, XFXWaveModule::MOD2_AMOUNT_PARAM, 0.0, 1.0, 0.0));
		addInput(Port::create<XFXWavePort>(Vec(319 - 11.635, 196.5 - 10.08), Port::INPUT, module, XFXWaveModule::MOD2_AMOUNT_INPUT));
		addParam(ParamWidget::create<XFXWaveSmallestKnob>(Vec(348 - 20/2, 196.5 - 20/2), module, XFXWaveModule::MOD2_AMOUNT_TRIM_PARAM, 0.0, 1.0, 0.5));
		addParam(ParamWidget::create<XFXWaveSwitch>(Vec(357 - 12.13/2, 162.5 - 20.56/2), module, XFXWaveModule::MOD2_POST_PARAM, 0.0, 1.0, 0.0));

		addParam(ParamWidget::create<XFXWaveSmallKnob>(Vec(287 - 25.78/2, 284.5 - 25.78/2), module, XFXWaveModule::MOD3_AMOUNT_PARAM, 0.0, 1.0, 0.0));
		addInput(Port::create<XFXWavePort>(Vec(319 - 11.635, 284.5 - 10.08), Port::INPUT, module, XFXWaveModule::MOD3_AMOUNT_INPUT));
		addParam(ParamWidget::create<XFXWaveSmallestKnob>(Vec(348 - 20/2, 284.5 - 20/2), module, XFXWaveModule::MOD3_AMOUNT_TRIM_PARAM, 0.0, 1.0, 0.5));
		addParam(ParamWidget::create<XFXWaveSwitch>(Vec(357 - 12.13/2, 250.5 - 20.56/2), module, XFXWaveModule::MOD3_POST_PARAM, 0.0, 1.0, 0.0));

		addInput(Port::create<XFXWavePort>(Vec(264.3 - 11.635, 328 - 10.08), Port::INPUT, module, XFXWaveModule::FM_INPUT));
		addParam(ParamWidget::create<XFXWaveSmallKnob>(Vec(232.3 - 25.78/2, 328 - 25.78/2), module, XFXWaveModule::FM_PARAM, 0.0, 1.0, 0.0));
		addInput(Port::create<XFXWavePort>(Vec(292.0 - 11.635, 328 - 10.08), Port::INPUT, module, XFXWaveModule::PITCH_INPUT));

		addOutput(Port::create<XFXWavePort>(Vec(329.0 - 11.635, 328 - 10.08), Port::OUTPUT, module, XFXWaveModule::OUT1_OUTPUT));
		addOutput(Port::create<XFXWavePort>(Vec(356.7 - 11.635, 328 - 10.08), Port::OUTPUT, module, XFXWaveModule::OUT2_OUTPUT));
	}

	Menu *createContextMenu() override {
		Menu *menu = ModuleWidget::createContextMenu();

		menu->addChild(construct<XFXResetHarmonicsDisplayItem>(&MenuItem::text, "Reset Harmonics", &XFXResetHarmonicsDisplayItem::module, dynamic_cast<XFXWaveModule*>(module)));

		return menu;
	}
};

Model *modelXFXWaveModule = Model::create<XFXWaveModule, XFXWaveModuleWidget>("Blamsoft", "Blamsoft-XFXWave", "XFX Wave", OSCILLATOR_TAG);
