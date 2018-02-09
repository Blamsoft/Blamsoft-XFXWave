#define OSC_UPDATE_DIVIDER 1

#define my_fmax(a, b) (((a) > (b)) ? (a) : (b))
#define midi_to_freq_sr(midi_num) (properties->master_tune_value*fastpow2((midi_num-69.0f)/12.0f)/INTERNAL_SAMPLE_RATE)
#define midi_to_freq(midi_num) (properties->master_tune_value*fastpow2((midi_num-69.0f)/12.0f))
#define my_sign(a) (((a) > 0) ? (1) : (-1))

inline TJBox_Float32 clip(TJBox_Float32 num) {
    num = (num < 0) ? 0 : num;
    num = (num > 1) ? 1 : num;
    return num;
}

inline TJBox_Float32 clip_bi(TJBox_Float32 num) {
    num = (num < -1) ? -1 : num;
    num = (num > +1) ? +1 : num;
    return num;
}

class my_rand_t {
private:
    int waveform;
public:
    my_rand_t(void) {
        waveform = 0;
    }
    inline void seed(int seed) {
        waveform = 1234567*seed*seed*seed;
    }
    inline void reset(void) {
        waveform = 0;
    }
    inline TJBox_Float32 tick(void) {
        waveform += 12345;
        waveform *= 1103515245;
        return 0.5f + 0.5f*waveform/2147483647.0f;
    }
};

class noise_t {
private:
    int waveform;
public:
    noise_t(void) {
        waveform = rand() % 2147483647;
    }
    inline TJBox_Float32 tick(void) {
        waveform += 12345;
        waveform *= 1103515245;
        return waveform/2147483647.0f;
    }
};

class oscillators_t {
private:
    // data
    int cross_fade_counter;
    TJBox_Float32 osc1_midi_num_with_mod_prev;
    TJBox_Float32 osc2_midi_num_with_mod_prev;
    TJBox_Float32 osc3_midi_num_with_mod_prev;
    TJBox_Float32 osc4_midi_num_with_mod_prev;
	class wavetables_t *wavetables;
    TJBox_Float32 osc1_unison_detune_prev;
    TJBox_Float32 osc2_unison_detune_prev;
    TJBox_Float32 osc3_unison_detune_prev;
    TJBox_Float32 osc4_unison_detune_prev;
    int osc1_unison_density_value_prev;
    int osc2_unison_density_value_prev;
    int osc3_unison_density_value_prev;
    int osc4_unison_density_value_prev;
    TJBox_Float32 osc1_unison_spread_filtered_prev;
    TJBox_Float32 osc2_unison_spread_filtered_prev;
    TJBox_Float32 osc3_unison_spread_filtered_prev;
    TJBox_Float32 osc4_unison_spread_filtered_prev;
    TJBox_Float32 osc1_unison_spread_mod;
    TJBox_Float32 osc2_unison_spread_mod;
    TJBox_Float32 osc3_unison_spread_mod;
    TJBox_Float32 osc4_unison_spread_mod;
    TJBox_Float32 osc1_unison_blend_filtered_prev;
    TJBox_Float32 osc2_unison_blend_filtered_prev;
    TJBox_Float32 osc3_unison_blend_filtered_prev;
    TJBox_Float32 osc4_unison_blend_filtered_prev;
    TJBox_Float32 osc1_unison_blend_mod;
    TJBox_Float32 osc2_unison_blend_mod;
    TJBox_Float32 osc3_unison_blend_mod;
    TJBox_Float32 osc4_unison_blend_mod;
    int osc1_octave_value_prev;
    int osc2_octave_value_prev;
    int osc3_octave_value_prev;
    int osc4_octave_value_prev;
    int osc1_semi_value_prev;
    int osc2_semi_value_prev;
    int osc3_semi_value_prev;
    int osc4_semi_value_prev;
    TJBox_Float32 osc1_fine_value_prev;
    TJBox_Float32 osc2_fine_value_prev;
    TJBox_Float32 osc3_fine_value_prev;
    TJBox_Float32 osc4_fine_value_prev;
    int osc1_unison_tuning_prev;
    int osc2_unison_tuning_prev;
    int osc3_unison_tuning_prev;
    int osc4_unison_tuning_prev;
    int max_unison_density;
    TJBox_Float32 master_tune_value_prev;
    float4x32 x[OSC1_UNISON_DENSITY_MAX];
    float4x32 midi_num_offsets[OSC1_UNISON_DENSITY_MAX];
    float4x32 frequencies[OSC1_UNISON_DENSITY_MAX];
    float4x32 frequencies_filtered[OSC1_UNISON_DENSITY_MAX];
    float4x32 masks[OSC1_UNISON_DENSITY_MAX];
    float4x32 spread_left_mult[OSC1_UNISON_DENSITY_MAX];
    float4x32 spread_right_mult[OSC1_UNISON_DENSITY_MAX];
    noise_t *noise;
    TJBox_Float32 osc1_pan_mod;
    TJBox_Float32 osc2_pan_mod;
    TJBox_Float32 osc3_pan_mod;
    TJBox_Float32 osc4_pan_mod;
    TJBox_Float32 osc1_level_mod;
    TJBox_Float32 osc2_level_mod;
    TJBox_Float32 osc3_level_mod;
    TJBox_Float32 osc4_level_mod;
    float4x32 iir_new_vec;
    float4x32 iir_old_vec;
    float4x32 mix_vec_filtered;
    float4x32 mix_vec;
    bool linear_fm_used;
    bool rm_used;
    bool pluck_used;
    int oversample_factor;
    int oversample_factor_prev;
    oversample_t *oversampler;
    circular_buffer_t *fm_in_samples;
    circular_buffer_t *fm_up_samples;
    circular_buffer_t *rm_in_samples;
    circular_buffer_t *rm_up_samples;
    circular_buffer_t *calc_samples[2];
    circular_buffer_t *out_samples[2];
    float4x32 output_for_fm_rm;
    float4x32 osc_mod3_amount_with_cv_with_mod_filtered;
    //int karplus_strong_counters[OSC1_UNISON_DENSITY_MAX][NUM_OSCILLATORS];
    //circular_buffer_mono_t *karplus_strong_buffers[OSC1_UNISON_DENSITY_MAX][NUM_OSCILLATORS];
    // functions
	// GUI Interface
	class data_t const *const properties;
	class outputs_t *const outputs;
public:
	// data
    my_rand_t *my_rand;
	bool force_update;
    bool new_note;
    int voice;
	// Public Interface
	oscillators_t(data_t const *const properties_init, outputs_t *const outputs_init, wavetables_t *wavetables_init, int voice_init);
    
    inline void tick(float4x32 *output, TJBox_Float32 *midi_nums, int my_counter) {
        if (my_counter % OSC_UPDATE_DIVIDER == 0 || force_update) {
            // slow rate
            calc_linear_fm_used();
            calc_rm_used();
            calc_pluck_used();
            
            oversample_factor = 1;
            if (linear_fm_used || rm_used) {
                if (properties->table_size == TABLE_SIZE_HIGH) {
                    oversample_factor = 4;
                }
                else if (properties->table_size == TABLE_SIZE_MEDIUM) {
                    oversample_factor = 2;
                }
                else {
                    oversample_factor = 1;
                }
            }
            if (oversample_factor != oversample_factor_prev) {
                force_update = true;
                oversample_factor_prev = oversample_factor;
            }
            
            // keyboard tracking
            TJBox_Float32 osc1_midi_num_diff = midi_nums[0] - 48;
            TJBox_Float32 osc2_midi_num_diff = midi_nums[1] - 48;
            TJBox_Float32 osc3_midi_num_diff = midi_nums[2] - 48;
            TJBox_Float32 osc4_midi_num_diff = midi_nums[3] - 48;
            osc1_midi_num_diff *= properties->osc1_kbd;
            osc2_midi_num_diff *= properties->osc2_kbd;
            osc3_midi_num_diff *= properties->osc3_kbd;
            osc4_midi_num_diff *= properties->osc4_kbd;
            TJBox_Float32 osc1_midi_num = 48 + osc1_midi_num_diff;
            TJBox_Float32 osc2_midi_num = 48 + osc2_midi_num_diff;
            TJBox_Float32 osc3_midi_num = 48 + osc3_midi_num_diff;
            TJBox_Float32 osc4_midi_num = 48 + osc4_midi_num_diff;
            
            // pitch modulation
            TJBox_Float32 midi_num_global_mod = /*48*routing->destination_pitch_value(voice)*/ + 2.0f*(properties->pitch_bend_with_cv_filtered - 0.5f)*properties->pitch_wheel_range;
            TJBox_Float32 osc1_midi_num_with_mod = osc1_midi_num + midi_num_global_mod /*+ 48*routing->destination_osc1_pitch_value(voice)*/;
            TJBox_Float32 osc2_midi_num_with_mod = osc2_midi_num + midi_num_global_mod /*+ 48*routing->destination_osc2_pitch_value(voice)*/;
            TJBox_Float32 osc3_midi_num_with_mod = osc3_midi_num + midi_num_global_mod /*+ 48*routing->destination_osc3_pitch_value(voice)*/;
            TJBox_Float32 osc4_midi_num_with_mod = osc4_midi_num + midi_num_global_mod /*+ 48*routing->destination_osc4_pitch_value(voice)*/;
            
            if (properties->cv_in_pitch_connected) {
                osc1_midi_num_with_mod += 48*properties->cv_in_pitch_value;
                osc2_midi_num_with_mod += 48*properties->cv_in_pitch_value;
                osc3_midi_num_with_mod += 48*properties->cv_in_pitch_value;
                osc4_midi_num_with_mod += 48*properties->cv_in_pitch_value;
            }
            
            if (properties->cv_in_osc1_pitch_connected) {
                osc1_midi_num_with_mod += 48*properties->cv_in_osc1_pitch_value;
            }
            if (properties->cv_in_osc2_pitch_connected) {
                osc2_midi_num_with_mod += 48*properties->cv_in_osc2_pitch_value;
            }
            if (properties->cv_in_osc3_pitch_connected) {
                osc3_midi_num_with_mod += 48*properties->cv_in_osc3_pitch_value;
            }
            if (properties->cv_in_osc4_pitch_connected) {
                osc4_midi_num_with_mod += 48*properties->cv_in_osc4_pitch_value;
            }
            
            if (force_update) {
                // phase
                for (int uni = 0; uni < OSC1_UNISON_DENSITY_MAX; uni++) {
                    // OSC 1
                    x[uni][OSC1] = properties->osc1_random*properties->osc1_random*properties->osc1_random*my_rand->tick();
                    x[uni][OSC2] = properties->osc2_random*properties->osc2_random*properties->osc2_random*my_rand->tick();
                    x[uni][OSC3] = properties->osc3_random*properties->osc3_random*properties->osc3_random*my_rand->tick();
                    x[uni][OSC4] = properties->osc4_random*properties->osc4_random*properties->osc4_random*my_rand->tick();
                }
            }
            
            // routing
            TJBox_Float32 osc1_fine_value = -0.5f + clip(properties->osc1_fine /*+ 0.5f*routing->destination_osc1_fine_value(voice) + 0.5f*routing->destination_fine_value(voice)*/);
            TJBox_Float32 osc2_fine_value = -0.5f + clip(properties->osc2_fine /*+ 0.5f*routing->destination_osc2_fine_value(voice) + 0.5f*routing->destination_fine_value(voice)*/);
            TJBox_Float32 osc3_fine_value = -0.5f + clip(properties->osc3_fine /*+ 0.5f*routing->destination_osc3_fine_value(voice) + 0.5f*routing->destination_fine_value(voice)*/);
            TJBox_Float32 osc4_fine_value = -0.5f + clip(properties->osc4_fine /*+ 0.5f*routing->destination_osc4_fine_value(voice) + 0.5f*routing->destination_fine_value(voice)*/);
            TJBox_Float32 osc1_unison_detune = clip(properties->osc1_unison_detune /*+ routing->destination_osc1_detune_value(voice)*/);
            TJBox_Float32 osc2_unison_detune = clip(properties->osc2_unison_detune /*+ routing->destination_osc2_detune_value(voice)*/);
            TJBox_Float32 osc3_unison_detune = clip(properties->osc3_unison_detune /*+ routing->destination_osc3_detune_value(voice)*/);
            TJBox_Float32 osc4_unison_detune = clip(properties->osc4_unison_detune /*+ routing->destination_osc4_detune_value(voice)*/);
            osc1_unison_spread_mod = 0; //routing->destination_osc1_spread_value(voice);
            osc2_unison_spread_mod = 0; //routing->destination_osc2_spread_value(voice);
            osc3_unison_spread_mod = 0; //routing->destination_osc3_spread_value(voice);
            osc4_unison_spread_mod = 0; //routing->destination_osc4_spread_value(voice);
            osc1_unison_blend_mod = 0; //routing->destination_osc1_blend_value(voice);
            osc2_unison_blend_mod = 0; //routing->destination_osc2_blend_value(voice);
            osc3_unison_blend_mod = 0; //routing->destination_osc3_blend_value(voice);
            osc4_unison_blend_mod = 0; //routing->destination_osc4_blend_value(voice);
            osc1_pan_mod = 0; //routing->destination_osc1_pan_value(voice);
            osc2_pan_mod = 0; //routing->destination_osc2_pan_value(voice);
            osc3_pan_mod = 0; //routing->destination_osc3_pan_value(voice);
            osc4_pan_mod = 0; //routing->destination_osc4_pan_value(voice);
            osc1_level_mod = 0; //routing->destination_osc1_level_value(voice);
            osc2_level_mod = 0; //routing->destination_osc2_level_value(voice);
            osc3_level_mod = 0; //routing->destination_osc3_level_value(voice);
            osc4_level_mod = 0; //routing->destination_osc4_level_value(voice);
            
            // Density
            // OSC 1
            if (properties->osc1_unison_density_value != osc1_unison_density_value_prev) {
                if (properties->osc1_unison_density_value == 1) {
					for (int uni = 0; uni < OSC1_UNISON_DENSITY_MAX; uni++) {
						midi_num_offsets[uni][OSC1] = 0.0;
					}
                }
                else if (properties->osc1_unison_density_value % 2) { // odd density
                    midi_num_offsets[0][OSC1] = 0.0;
                    for (int uni = 1; uni < OSC1_UNISON_DENSITY_MAX; uni+=2) {
                        midi_num_offsets[uni+0][OSC1] = +(uni+1.0f)/(properties->osc1_unison_density_value-1);
                        if (uni < OSC1_UNISON_DENSITY_MAX-1) {
							midi_num_offsets[uni+1][OSC1] = -(uni+1.0f)/(properties->osc1_unison_density_value-1);
						}
					}
                }
                else { // even density
                    for (int uni = 0; uni < OSC1_UNISON_DENSITY_MAX; uni+=2) {
                        midi_num_offsets[uni+0][OSC1] = +(uni+2.0f)/properties->osc1_unison_density_value;
                        midi_num_offsets[uni+1][OSC1] = -(uni+2.0f)/properties->osc1_unison_density_value;
                    }
                }
                max_unison_density = my_fmax(properties->osc1_unison_density_value, my_fmax(properties->osc2_unison_density_value, my_fmax(properties->osc3_unison_density_value, properties->osc4_unison_density_value)));
                osc1_unison_detune_prev = -1.0f;
                osc1_unison_spread_filtered_prev = -1.0f;
                osc1_unison_blend_filtered_prev = -1.0f;
                osc1_unison_density_value_prev = properties->osc1_unison_density_value;
            }

            // OSC 2
            if (properties->osc2_unison_density_value != osc2_unison_density_value_prev) {
                if (properties->osc2_unison_density_value == 1) {
					for (int uni = 0; uni < OSC2_UNISON_DENSITY_MAX; uni++) {
						midi_num_offsets[uni][OSC2] = 0.0;
					}
                }
                else if (properties->osc2_unison_density_value % 2) { // odd density
                    midi_num_offsets[0][OSC2] = 0.0;
                    for (int uni = 1; uni < OSC2_UNISON_DENSITY_MAX; uni+=2) {
                        midi_num_offsets[uni+0][OSC2] = +(uni+1.0f)/(properties->osc2_unison_density_value-1);
						if (uni < OSC2_UNISON_DENSITY_MAX-1) {
							midi_num_offsets[uni+1][OSC2] = -(uni+1.0f)/(properties->osc2_unison_density_value-1);
						}
					}
                }
                else { // even density
                    for (int uni = 0; uni < OSC2_UNISON_DENSITY_MAX; uni+=2) {
                        midi_num_offsets[uni+0][OSC2] = +(uni+2.0f)/properties->osc2_unison_density_value;
                        midi_num_offsets[uni+1][OSC2] = -(uni+2.0f)/properties->osc2_unison_density_value;
                    }
                }
                max_unison_density = my_fmax(properties->osc1_unison_density_value, my_fmax(properties->osc2_unison_density_value, my_fmax(properties->osc3_unison_density_value, properties->osc4_unison_density_value)));
                osc2_unison_detune_prev = -1.0f;
                osc2_unison_spread_filtered_prev = -1.0f;
                osc2_unison_blend_filtered_prev = -1.0f;
                osc2_unison_density_value_prev = properties->osc2_unison_density_value;
            }
            
            // OSC 3
            if (properties->osc3_unison_density_value != osc3_unison_density_value_prev) {
                if (properties->osc3_unison_density_value == 1) {
					for (int uni = 0; uni < OSC3_UNISON_DENSITY_MAX; uni++) {
						midi_num_offsets[uni][OSC3] = 0.0;
					}
                }
                else if (properties->osc3_unison_density_value % 2) { // odd density
                    midi_num_offsets[0][OSC3] = 0.0;
                    for (int uni = 1; uni < OSC3_UNISON_DENSITY_MAX; uni+=2) {
                        midi_num_offsets[uni+0][OSC3] = +(uni+1.0f)/(properties->osc3_unison_density_value-1);
                        if (uni < OSC3_UNISON_DENSITY_MAX-1) {
							midi_num_offsets[uni+1][OSC3] = -(uni+1.0f)/(properties->osc3_unison_density_value-1);
						}
					}
                }
                else { // even density
                    for (int uni = 0; uni < OSC3_UNISON_DENSITY_MAX; uni+=2) {
                        midi_num_offsets[uni+0][OSC3] = +(uni+2.0f)/properties->osc3_unison_density_value;
                        midi_num_offsets[uni+1][OSC3] = -(uni+2.0f)/properties->osc3_unison_density_value;
                    }
                }
                max_unison_density = my_fmax(properties->osc1_unison_density_value, my_fmax(properties->osc2_unison_density_value, my_fmax(properties->osc3_unison_density_value, properties->osc4_unison_density_value)));
                osc3_unison_detune_prev = -1.0f;
                osc3_unison_spread_filtered_prev = -1.0f;
                osc3_unison_blend_filtered_prev = -1.0f;
                osc3_unison_density_value_prev = properties->osc3_unison_density_value;
            }
            
            // OSC 4
            if (properties->osc4_unison_density_value != osc4_unison_density_value_prev) {
                if (properties->osc4_unison_density_value % 2) { // odd density
                    midi_num_offsets[0][OSC4] = 0.0;
                    TJBox_Float32 mult = 2.0f/(OSC4_UNISON_DENSITY_MAX-1);
                    for (int uni = 1; uni < OSC4_UNISON_DENSITY_MAX; uni+=2) {
                        midi_num_offsets[uni+0][OSC4] = +mult;
						if (uni < OSC4_UNISON_DENSITY_MAX-1) {
							midi_num_offsets[uni+1][OSC4] = -mult;
						}
                        mult += 2.0f/(OSC4_UNISON_DENSITY_MAX-1);
                    }
                }
                else {
                    TJBox_Float32 mult = 2.0f/OSC4_UNISON_DENSITY_MAX;
                    for (int uni = 0; uni < OSC4_UNISON_DENSITY_MAX; uni+=2) {
                        midi_num_offsets[uni+0][OSC4] = +mult;
                        midi_num_offsets[uni+1][OSC4] = -mult;
                        mult += 2.0f/OSC4_UNISON_DENSITY_MAX;
                    }
                }
                max_unison_density = my_fmax(properties->osc1_unison_density_value, my_fmax(properties->osc2_unison_density_value, my_fmax(properties->osc3_unison_density_value, properties->osc4_unison_density_value)));
                osc4_unison_detune_prev = -1.0f;
                osc4_unison_spread_filtered_prev = -1.0f;
                osc4_unison_blend_filtered_prev = -1.0f;
                osc4_unison_density_value_prev = properties->osc4_unison_density_value;
            }
            
            // Frequencies
            if (force_update || properties->master_tune_value != master_tune_value_prev || osc1_midi_num_with_mod != osc1_midi_num_with_mod_prev || osc1_unison_detune != osc1_unison_detune_prev || properties->osc1_octave_value != osc1_octave_value_prev || properties->osc1_semi_value != osc1_semi_value_prev || osc1_fine_value != osc1_fine_value_prev || properties->osc1_unison_tuning != osc1_unison_tuning_prev) {
                for (int uni = 0; uni < OSC1_UNISON_DENSITY_MAX; uni++) {
                    TJBox_Float32 midi_num_offset = 0.0;
                    int fixed_midi_num_offset = 0;
                    if (properties->osc1_unison_tuning == OSC1_UNISON_TUNING_LINEAR) {
                        midi_num_offset = midi_num_offsets[uni][OSC1];
                    }
                    else if (properties->osc1_unison_tuning == OSC1_UNISON_TUNING_EXP) {
                        midi_num_offset = my_sign(midi_num_offsets[uni][OSC1])*(exp(my_fabs(midi_num_offsets[uni][OSC1]))-1)/(exp(1.0f)-1);
                    }
                    else if (properties->osc1_unison_tuning == OSC1_UNISON_TUNING_LOG) {
                        midi_num_offset = my_sign(midi_num_offsets[uni][OSC1])*log(my_fabs(midi_num_offsets[uni][OSC1])+1)/log(2.0f);
                    }
                    else if (properties->osc1_unison_tuning == OSC1_UNISON_TUNING_SQUARE) {
                        midi_num_offset = my_sign(midi_num_offsets[uni][OSC1])*midi_num_offsets[uni][OSC1]*midi_num_offsets[uni][OSC1];
                    }
                    else if (properties->osc1_unison_tuning == OSC1_UNISON_TUNING_SQRT) {
                        midi_num_offset = my_sign(midi_num_offsets[uni][OSC1])*sqrt(my_fabs(midi_num_offsets[uni][OSC1]));
                    }
                    else if (properties->osc1_unison_tuning == OSC1_UNISON_TUNING_CUBE) {
                        midi_num_offset = my_sign(midi_num_offsets[uni][OSC1])*my_fabs(midi_num_offsets[uni][OSC1]*midi_num_offsets[uni][OSC1]*midi_num_offsets[uni][OSC1]);
                    }
                    else if (properties->osc1_unison_tuning == OSC1_UNISON_TUNING_FOURTH) {
                        midi_num_offset = midi_num_offsets[uni][OSC1]/2.0f;
                        if (uni == 1 || uni == 2 || uni == 5 || uni == 6) {
                            fixed_midi_num_offset = 5;
                        }
                    }
                    else if (properties->osc1_unison_tuning == OSC1_UNISON_TUNING_FIFTH) {
                        midi_num_offset = midi_num_offsets[uni][OSC1]/2.0f;;
                        if (uni == 1 || uni == 2 || uni == 5 || uni == 6) {
                            fixed_midi_num_offset = 7;
                        }
                    }
                    else if (properties->osc1_unison_tuning == OSC1_UNISON_TUNING_OCT_UP) {
                        midi_num_offset = midi_num_offsets[uni][OSC1]/2.0f;;
                        if (uni == 1 || uni == 2 || uni == 5 || uni == 6) {
                            fixed_midi_num_offset = 12;
                        }
                    }
                    else if (properties->osc1_unison_tuning == OSC1_UNISON_TUNING_OCT_UP_DN) {
                        midi_num_offset = midi_num_offsets[uni][OSC1]/2.0f;;
                        if (uni == 1 || uni == 2 || uni == 5 || uni == 6) {
                            fixed_midi_num_offset = 12;
                        }
                        else {
                            fixed_midi_num_offset = -12;
                        }
                    }
                    TJBox_Float32 osc1_note = osc1_midi_num_with_mod + 12*properties->osc1_octave_value + properties->osc1_semi_value + osc1_fine_value + fixed_midi_num_offset + 0.75f*midi_num_offset*2.4f*osc1_unison_detune*osc1_unison_detune*osc1_unison_detune;
                    frequencies[uni][OSC1] = midi_to_freq_sr(osc1_note)/oversample_factor;
                    if (frequencies[uni][OSC1] < 1.0f/INTERNAL_SAMPLE_RATE) {
                        frequencies[uni][OSC1] = 1.0f/INTERNAL_SAMPLE_RATE;
                    }
                    else if (frequencies[uni][OSC1] > 20000.0f/INTERNAL_SAMPLE_RATE) {
                        frequencies[uni][OSC1] = 20000.0f/INTERNAL_SAMPLE_RATE;
                    }
                }
                osc1_unison_detune_prev = osc1_unison_detune;
                osc1_octave_value_prev = properties->osc1_octave_value;
                osc1_semi_value_prev = properties->osc1_semi_value;
                osc1_fine_value_prev = osc1_fine_value;
                osc1_unison_tuning_prev = properties->osc1_unison_tuning;
                osc1_midi_num_with_mod_prev = osc1_midi_num_with_mod;
            }
            
            if (force_update || properties->master_tune_value != master_tune_value_prev || osc2_midi_num_with_mod != osc2_midi_num_with_mod_prev || osc2_unison_detune != osc2_unison_detune_prev || properties->osc2_octave_value != osc2_octave_value_prev || properties->osc2_semi_value != osc2_semi_value_prev || osc2_fine_value != osc2_fine_value_prev || properties->osc2_unison_tuning != osc2_unison_tuning_prev) {
                for (int uni = 0; uni < OSC2_UNISON_DENSITY_MAX; uni++) {
                    TJBox_Float32 midi_num_offset = 0.0;
                    int fixed_midi_num_offset = 0;
                    if (properties->osc2_unison_tuning == OSC2_UNISON_TUNING_LINEAR) {
                        midi_num_offset = midi_num_offsets[uni][OSC2];
                    }
                    else if (properties->osc2_unison_tuning == OSC2_UNISON_TUNING_EXP) {
                        midi_num_offset = my_sign(midi_num_offsets[uni][OSC2])*(exp(my_fabs(midi_num_offsets[uni][OSC2]))-1)/(exp(1.0f)-1);
                    }
                    else if (properties->osc2_unison_tuning == OSC2_UNISON_TUNING_LOG) {
                        midi_num_offset = my_sign(midi_num_offsets[uni][OSC2])*log(my_fabs(midi_num_offsets[uni][OSC2])+1)/log(2.0f);
                    }
                    else if (properties->osc2_unison_tuning == OSC2_UNISON_TUNING_SQUARE) {
                        midi_num_offset = my_sign(midi_num_offsets[uni][OSC2])*midi_num_offsets[uni][OSC2]*midi_num_offsets[uni][OSC2];
                    }
                    else if (properties->osc2_unison_tuning == OSC2_UNISON_TUNING_SQRT) {
                        midi_num_offset = my_sign(midi_num_offsets[uni][OSC2])*sqrt(my_fabs(midi_num_offsets[uni][OSC2]));
                    }
                    else if (properties->osc2_unison_tuning == OSC2_UNISON_TUNING_CUBE) {
                        midi_num_offset = my_sign(midi_num_offsets[uni][OSC2])*my_fabs(midi_num_offsets[uni][OSC2]*midi_num_offsets[uni][OSC2]*midi_num_offsets[uni][OSC2]);
                    }
                    else if (properties->osc2_unison_tuning == OSC2_UNISON_TUNING_FOURTH) {
                        midi_num_offset = midi_num_offsets[uni][OSC2]/2.0f;
                        if (uni == 1 || uni == 2 || uni == 5 || uni == 6) {
                            fixed_midi_num_offset = 5;
                        }
                    }
                    else if (properties->osc2_unison_tuning == OSC2_UNISON_TUNING_FIFTH) {
                        midi_num_offset = midi_num_offsets[uni][OSC2]/2.0f;
                        if (uni == 1 || uni == 2 || uni == 5 || uni == 6) {
                            fixed_midi_num_offset = 7;
                        }
                    }
                    else if (properties->osc2_unison_tuning == OSC2_UNISON_TUNING_OCT_UP) {
                        midi_num_offset = midi_num_offsets[uni][OSC2]/2.0f;
                        if (uni == 1 || uni == 2 || uni == 5 || uni == 6) {
                            fixed_midi_num_offset = 12;
                        }
                    }
                    else if (properties->osc2_unison_tuning == OSC2_UNISON_TUNING_OCT_UP_DN) {
                        midi_num_offset = midi_num_offsets[uni][OSC2]/2.0f;
                        if (uni == 1 || uni == 2 || uni == 5 || uni == 6) {
                            fixed_midi_num_offset = 12;
                        }
                        else {
                            fixed_midi_num_offset = -12;
                        }
                    }
                    TJBox_Float32 osc2_note = osc2_midi_num_with_mod + 12*properties->osc2_octave_value + properties->osc2_semi_value + osc2_fine_value + fixed_midi_num_offset + 0.75f*midi_num_offset*2.4f*osc2_unison_detune*osc2_unison_detune*osc2_unison_detune;
                    frequencies[uni][OSC2] = midi_to_freq_sr(osc2_note)/oversample_factor;
                    if (frequencies[uni][OSC2] < 1.0f/INTERNAL_SAMPLE_RATE) {
                        frequencies[uni][OSC2] = 1.0f/INTERNAL_SAMPLE_RATE;
                    }
                    else if (frequencies[uni][OSC2] > 20000.0f/INTERNAL_SAMPLE_RATE) {
                        frequencies[uni][OSC2] = 20000.0f/INTERNAL_SAMPLE_RATE;
                    }
                }
                osc2_unison_detune_prev = osc2_unison_detune;
                osc2_octave_value_prev = properties->osc2_octave_value;
                osc2_semi_value_prev = properties->osc2_semi_value;
                osc2_fine_value_prev = osc2_fine_value;
                osc2_unison_tuning_prev = properties->osc2_unison_tuning;
                osc2_midi_num_with_mod_prev = osc2_midi_num_with_mod;
            }
            
            if (force_update || properties->master_tune_value != master_tune_value_prev || osc3_midi_num_with_mod != osc3_midi_num_with_mod_prev || osc3_unison_detune != osc3_unison_detune_prev || properties->osc3_octave_value != osc3_octave_value_prev || properties->osc3_semi_value != osc3_semi_value_prev || osc3_fine_value != osc3_fine_value_prev || properties->osc3_unison_tuning != osc3_unison_tuning_prev) {
                for (int uni = 0; uni < OSC3_UNISON_DENSITY_MAX; uni++) {
                    TJBox_Float32 midi_num_offset = 0.0;
                    int fixed_midi_num_offset = 0;
                    if (properties->osc3_unison_tuning == OSC3_UNISON_TUNING_LINEAR) {
                        midi_num_offset = midi_num_offsets[uni][OSC3];
                    }
                    else if (properties->osc3_unison_tuning == OSC3_UNISON_TUNING_EXP) {
                        midi_num_offset = my_sign(midi_num_offsets[uni][OSC3])*(exp(my_fabs(midi_num_offsets[uni][OSC3]))-1)/(exp(1.0f)-1);
                    }
                    else if (properties->osc3_unison_tuning == OSC3_UNISON_TUNING_LOG) {
                        midi_num_offset = my_sign(midi_num_offsets[uni][OSC3])*log(my_fabs(midi_num_offsets[uni][OSC3])+1)/log(2.0f);
                    }
                    else if (properties->osc3_unison_tuning == OSC3_UNISON_TUNING_SQUARE) {
                        midi_num_offset = my_sign(midi_num_offsets[uni][OSC3])*midi_num_offsets[uni][OSC3]*midi_num_offsets[uni][OSC3];
                    }
                    else if (properties->osc3_unison_tuning == OSC3_UNISON_TUNING_SQRT) {
                        midi_num_offset = my_sign(midi_num_offsets[uni][OSC3])*sqrt(my_fabs(midi_num_offsets[uni][OSC3]));
                    }
                    else if (properties->osc3_unison_tuning == OSC3_UNISON_TUNING_CUBE) {
                        midi_num_offset = my_sign(midi_num_offsets[uni][OSC3])*my_fabs(midi_num_offsets[uni][OSC3]*midi_num_offsets[uni][OSC3]*midi_num_offsets[uni][OSC3]);
                    }
                    else if (properties->osc3_unison_tuning == OSC3_UNISON_TUNING_FOURTH) {
                        midi_num_offset = midi_num_offsets[uni][OSC3]/2.0f;
                        if (uni == 1 || uni == 2 || uni == 5 || uni == 6) {
                            fixed_midi_num_offset = 5;
                        }
                    }
                    else if (properties->osc3_unison_tuning == OSC3_UNISON_TUNING_FIFTH) {
                        midi_num_offset = midi_num_offsets[uni][OSC3]/2.0f;
                        if (uni == 1 || uni == 2 || uni == 5 || uni == 6) {
                            fixed_midi_num_offset = 7;
                        }
                    }
                    else if (properties->osc3_unison_tuning == OSC3_UNISON_TUNING_OCT_UP) {
                        midi_num_offset = midi_num_offsets[uni][OSC3]/2.0f;
                        if (uni == 1 || uni == 2 || uni == 5 || uni == 6) {
                            fixed_midi_num_offset = 12;
                        }
                    }
                    else if (properties->osc3_unison_tuning == OSC3_UNISON_TUNING_OCT_UP_DN) {
                        midi_num_offset = midi_num_offsets[uni][OSC3]/2.0f;
                        if (uni == 1 || uni == 2 || uni == 5 || uni == 6) {
                            fixed_midi_num_offset = 12;
                        }
                        else {
                            fixed_midi_num_offset = -12;
                        }
                    }
                    TJBox_Float32 osc3_note = osc3_midi_num_with_mod + 12*properties->osc3_octave_value + properties->osc3_semi_value + osc3_fine_value + fixed_midi_num_offset + 0.75f*midi_num_offset*2.4f*osc3_unison_detune*osc3_unison_detune*osc3_unison_detune;
                    frequencies[uni][OSC3] = midi_to_freq_sr(osc3_note)/oversample_factor;
                    if (frequencies[uni][OSC3] < 1.0f/INTERNAL_SAMPLE_RATE) {
                        frequencies[uni][OSC3] = 1.0f/INTERNAL_SAMPLE_RATE;
                    }
                    else if (frequencies[uni][OSC3] > 20000.0f/INTERNAL_SAMPLE_RATE) {
                        frequencies[uni][OSC3] = 20000.0f/INTERNAL_SAMPLE_RATE;
                    }
                }
                osc3_unison_detune_prev = osc3_unison_detune;
                osc3_octave_value_prev = properties->osc3_octave_value;
                osc3_semi_value_prev = properties->osc3_semi_value;
                osc3_fine_value_prev = osc3_fine_value;
                osc3_unison_tuning_prev = properties->osc3_unison_tuning;
                osc3_midi_num_with_mod_prev = osc3_midi_num_with_mod;
            }
            
            if (force_update || properties->master_tune_value != master_tune_value_prev || osc4_midi_num_with_mod != osc4_midi_num_with_mod_prev || osc4_unison_detune != osc4_unison_detune_prev || properties->osc4_octave_value != osc4_octave_value_prev || properties->osc4_semi_value != osc4_semi_value_prev || osc4_fine_value != osc4_fine_value_prev || properties->osc4_unison_tuning != osc4_unison_tuning_prev) {
                for (int uni = 0; uni < OSC4_UNISON_DENSITY_MAX; uni++) {
                    TJBox_Float32 midi_num_offset = 0.0;
                    int fixed_midi_num_offset = 0;
                    if (properties->osc4_unison_tuning == OSC4_UNISON_TUNING_LINEAR) {
                        midi_num_offset = midi_num_offsets[uni][OSC4];
                    }
                    else if (properties->osc4_unison_tuning == OSC4_UNISON_TUNING_EXP) {
                        midi_num_offset = my_sign(midi_num_offsets[uni][OSC4])*(exp(my_fabs(midi_num_offsets[uni][OSC4]))-1)/(exp(1.0f)-1);
                    }
                    else if (properties->osc4_unison_tuning == OSC4_UNISON_TUNING_LOG) {
                        midi_num_offset = my_sign(midi_num_offsets[uni][OSC4])*log(my_fabs(midi_num_offsets[uni][OSC4])+1)/log(2.0f);
                    }
                    else if (properties->osc4_unison_tuning == OSC4_UNISON_TUNING_SQUARE) {
                        midi_num_offset = my_sign(midi_num_offsets[uni][OSC4])*midi_num_offsets[uni][OSC4]*midi_num_offsets[uni][OSC4];
                    }
                    else if (properties->osc4_unison_tuning == OSC4_UNISON_TUNING_SQRT) {
                        midi_num_offset = my_sign(midi_num_offsets[uni][OSC4])*sqrt(my_fabs(midi_num_offsets[uni][OSC4]));
                    }
                    else if (properties->osc4_unison_tuning == OSC4_UNISON_TUNING_CUBE) {
                        midi_num_offset = my_sign(midi_num_offsets[uni][OSC4])*my_fabs(midi_num_offsets[uni][OSC4]*midi_num_offsets[uni][OSC4]*midi_num_offsets[uni][OSC4]);
                    }
                    else if (properties->osc4_unison_tuning == OSC4_UNISON_TUNING_FOURTH) {
                        midi_num_offset = midi_num_offsets[uni][OSC4]/2.0f;
                        if (uni == 1 || uni == 2 || uni == 5 || uni == 6) {
                            fixed_midi_num_offset = 5;
                        }
                    }
                    else if (properties->osc4_unison_tuning == OSC4_UNISON_TUNING_FIFTH) {
                        midi_num_offset = midi_num_offsets[uni][OSC4]/2.0f;
                        if (uni == 1 || uni == 2 || uni == 5 || uni == 6) {
                            fixed_midi_num_offset = 7;
                        }
                    }
                    else if (properties->osc4_unison_tuning == OSC4_UNISON_TUNING_OCT_UP) {
                        midi_num_offset = midi_num_offsets[uni][OSC4]/2.0f;
                        if (uni == 1 || uni == 2 || uni == 5 || uni == 6) {
                            fixed_midi_num_offset = 12;
                        }
                    }
                    else if (properties->osc4_unison_tuning == OSC4_UNISON_TUNING_OCT_UP_DN) {
                        midi_num_offset = midi_num_offsets[uni][OSC4]/2.0f;
                        if (uni == 1 || uni == 2 || uni == 5 || uni == 6) {
                            fixed_midi_num_offset = 12;
                        }
                        else {
                            fixed_midi_num_offset = -12;
                        }
                    }
                    TJBox_Float32 osc4_note = osc4_midi_num_with_mod + 12*properties->osc4_octave_value + properties->osc4_semi_value + osc4_fine_value + fixed_midi_num_offset + 0.75f*midi_num_offset*2.4f*osc4_unison_detune*osc4_unison_detune*osc4_unison_detune;
                    frequencies[uni][OSC4] = midi_to_freq_sr(osc4_note)/oversample_factor;
                    if (frequencies[uni][OSC4] < 1.0f/INTERNAL_SAMPLE_RATE) {
                        frequencies[uni][OSC4] = 1.0f/INTERNAL_SAMPLE_RATE;
                    }
                    else if (frequencies[uni][OSC4] > 20000.0f/INTERNAL_SAMPLE_RATE) {
                        frequencies[uni][OSC4] = 20000.0f/INTERNAL_SAMPLE_RATE;
                    }
                }
                osc4_unison_detune_prev = osc4_unison_detune;
                osc4_octave_value_prev = properties->osc4_octave_value;
                osc4_semi_value_prev = properties->osc4_semi_value;
                osc4_fine_value_prev = osc4_fine_value;
                osc4_unison_tuning_prev = properties->osc4_unison_tuning;
            }
            master_tune_value_prev = properties->master_tune_value;
            
            // OSC 1
            // Position
            TJBox_Float32 osc1_wavetable_position_with_cv_value_with_mod = properties->osc1_wavetable_position_with_cv_value-1;
            TJBox_Float32 mod = 0; //clip_bi(routing->destination_osc1_pos_value(voice));
            if (mod > 0.0) {
                osc1_wavetable_position_with_cv_value_with_mod += (255 - osc1_wavetable_position_with_cv_value_with_mod)*mod;
            }
            else {
                osc1_wavetable_position_with_cv_value_with_mod += osc1_wavetable_position_with_cv_value_with_mod*mod;
            }
            int osc1_wavetable_position = (int)(osc1_wavetable_position_with_cv_value_with_mod + 0.5f);
            // Mod 1
            TJBox_Float32 osc1_mod1_amount_with_cv_with_mod = properties->osc1_mod1_amount_with_cv_filtered;
            mod = 0; //clip_bi(routing->destination_osc1_mod_1_amt_value(voice));
            if (mod > 0.0) {
                osc1_mod1_amount_with_cv_with_mod += (1.0f - osc1_mod1_amount_with_cv_with_mod)*mod;
            }
            else {
                osc1_mod1_amount_with_cv_with_mod += osc1_mod1_amount_with_cv_with_mod*mod;
            }
            int osc1_mod1_amount_with_cv = (int)(MOD_AMT_MAX*osc1_mod1_amount_with_cv_with_mod + 0.5f);
            // Mod 2
            TJBox_Float32 osc1_mod2_amount_with_cv_with_mod = properties->osc1_mod2_amount_with_cv_filtered;
            mod = 0; //clip_bi(routing->destination_osc1_mod_2_amt_value(voice));
            if (mod > 0.0) {
                osc1_mod2_amount_with_cv_with_mod += (1.0f - osc1_mod2_amount_with_cv_with_mod)*mod;
            }
            else {
                osc1_mod2_amount_with_cv_with_mod += osc1_mod2_amount_with_cv_with_mod*mod;
            }
            int osc1_mod2_amount_with_cv = (int)(MOD_AMT_MAX*osc1_mod2_amount_with_cv_with_mod + 0.5f);
            // Mod 3
            TJBox_Float32 osc1_mod3_amount_with_cv_with_mod = properties->osc1_mod3_amount_with_cv_filtered;
            mod = 0; //clip_bi(routing->destination_osc1_mod_3_amt_value(voice));
            if (mod > 0.0) {
                osc1_mod3_amount_with_cv_with_mod += (1.0f - osc1_mod3_amount_with_cv_with_mod)*mod;
            }
            else {
                osc1_mod3_amount_with_cv_with_mod += osc1_mod3_amount_with_cv_with_mod*mod;
            }
            int osc1_mod3_amount_with_cv = (int)(MOD_AMT_MAX*osc1_mod3_amount_with_cv_with_mod + 0.5f);
            
            // OSC 2
            // Position
            TJBox_Float32 osc2_wavetable_position_with_cv_value_with_mod = properties->osc2_wavetable_position_with_cv_value-1;
            mod = 0; //clip_bi(routing->destination_osc2_pos_value(voice));
            if (mod > 0.0) {
                osc2_wavetable_position_with_cv_value_with_mod += (255 - osc2_wavetable_position_with_cv_value_with_mod)*mod;
            }
            else {
                osc2_wavetable_position_with_cv_value_with_mod += osc2_wavetable_position_with_cv_value_with_mod*mod;
            }
            int osc2_wavetable_position = (int)(osc2_wavetable_position_with_cv_value_with_mod + 0.5f);
            // Mod 1
            TJBox_Float32 osc2_mod1_amount_with_cv_with_mod = properties->osc2_mod1_amount_with_cv_filtered;
            mod = 0; //clip_bi(routing->destination_osc2_mod_1_amt_value(voice));
            if (mod > 0.0) {
                osc2_mod1_amount_with_cv_with_mod += (1.0f - osc2_mod1_amount_with_cv_with_mod)*mod;
            }
            else {
                osc2_mod1_amount_with_cv_with_mod += osc2_mod1_amount_with_cv_with_mod*mod;
            }
            int osc2_mod1_amount_with_cv = (int)(MOD_AMT_MAX*osc2_mod1_amount_with_cv_with_mod + 0.5f);
            // Mod 2
            TJBox_Float32 osc2_mod2_amount_with_cv_with_mod = properties->osc2_mod2_amount_with_cv_filtered;
            mod = 0; //clip_bi(routing->destination_osc2_mod_2_amt_value(voice));
            if (mod > 0.0) {
                osc2_mod2_amount_with_cv_with_mod += (1.0f - osc2_mod2_amount_with_cv_with_mod)*mod;
            }
            else {
                osc2_mod2_amount_with_cv_with_mod += osc2_mod2_amount_with_cv_with_mod*mod;
            }
            int osc2_mod2_amount_with_cv = (int)(MOD_AMT_MAX*osc2_mod2_amount_with_cv_with_mod + 0.5f);
            // Mod 3
            TJBox_Float32 osc2_mod3_amount_with_cv_with_mod = properties->osc2_mod3_amount_with_cv_filtered;
            mod = 0; //clip_bi(routing->destination_osc2_mod_3_amt_value(voice));
            if (mod > 0.0) {
                osc2_mod3_amount_with_cv_with_mod += (1.0f - osc2_mod3_amount_with_cv_with_mod)*mod;
            }
            else {
                osc2_mod3_amount_with_cv_with_mod += osc2_mod3_amount_with_cv_with_mod*mod;
            }
            int osc2_mod3_amount_with_cv = (int)(MOD_AMT_MAX*osc2_mod3_amount_with_cv_with_mod + 0.5f);
            
            // OSC 3
            // Position
            TJBox_Float32 osc3_wavetable_position_with_cv_value_with_mod = properties->osc3_wavetable_position_with_cv_value-1;
            mod = 0; //clip_bi(routing->destination_osc3_pos_value(voice));
            if (mod > 0.0) {
                osc3_wavetable_position_with_cv_value_with_mod += (255 - osc3_wavetable_position_with_cv_value_with_mod)*mod;
            }
            else {
                osc3_wavetable_position_with_cv_value_with_mod += osc3_wavetable_position_with_cv_value_with_mod*mod;
            }
            int osc3_wavetable_position = (int)(osc3_wavetable_position_with_cv_value_with_mod + 0.5f);
            // Mod 1
            TJBox_Float32 osc3_mod1_amount_with_cv_with_mod = properties->osc3_mod1_amount_with_cv_filtered;
            mod = 0; //clip_bi(routing->destination_osc3_mod_1_amt_value(voice));
            if (mod > 0.0) {
                osc3_mod1_amount_with_cv_with_mod += (1.0f - osc3_mod1_amount_with_cv_with_mod)*mod;
            }
            else {
                osc3_mod1_amount_with_cv_with_mod += osc3_mod1_amount_with_cv_with_mod*mod;
            }
            int osc3_mod1_amount_with_cv = (int)(MOD_AMT_MAX*osc3_mod1_amount_with_cv_with_mod + 0.5f);
            // Mod 2
            TJBox_Float32 osc3_mod2_amount_with_cv_with_mod = properties->osc3_mod2_amount_with_cv_filtered;
            mod = 0; //clip_bi(routing->destination_osc3_mod_2_amt_value(voice));
            if (mod > 0.0) {
                osc3_mod2_amount_with_cv_with_mod += (1.0f - osc3_mod2_amount_with_cv_with_mod)*mod;
            }
            else {
                osc3_mod2_amount_with_cv_with_mod += osc3_mod2_amount_with_cv_with_mod*mod;
            }
            int osc3_mod2_amount_with_cv = (int)(MOD_AMT_MAX*osc3_mod2_amount_with_cv_with_mod + 0.5f);
            // Mod 3
            TJBox_Float32 osc3_mod3_amount_with_cv_with_mod = properties->osc3_mod3_amount_with_cv_filtered;
            mod = 0; //clip_bi(routing->destination_osc3_mod_3_amt_value(voice));
            if (mod > 0.0) {
                osc3_mod3_amount_with_cv_with_mod += (1.0f - osc3_mod3_amount_with_cv_with_mod)*mod;
            }
            else {
                osc3_mod3_amount_with_cv_with_mod += osc3_mod3_amount_with_cv_with_mod*mod;
            }
            int osc3_mod3_amount_with_cv = (int)(MOD_AMT_MAX*osc3_mod3_amount_with_cv_with_mod + 0.5f);
            
            // OSC 4
            // Position
            TJBox_Float32 osc4_wavetable_position_with_cv_value_with_mod = properties->osc4_wavetable_position_with_cv_value-1;
            mod = 0; //clip_bi(routing->destination_osc4_pos_value(voice));
            if (mod > 0.0) {
                osc4_wavetable_position_with_cv_value_with_mod += (255 - osc4_wavetable_position_with_cv_value_with_mod)*mod;
            }
            else {
                osc4_wavetable_position_with_cv_value_with_mod += osc4_wavetable_position_with_cv_value_with_mod*mod;
            }
            int osc4_wavetable_position = (int)(osc4_wavetable_position_with_cv_value_with_mod + 0.5f);
            // Mod 1
            TJBox_Float32 osc4_mod1_amount_with_cv_with_mod = properties->osc4_mod1_amount_with_cv_filtered;
            mod = 0; //clip_bi(routing->destination_osc4_mod_1_amt_value(voice));
            if (mod > 0.0) {
                osc4_mod1_amount_with_cv_with_mod += (1.0f - osc4_mod1_amount_with_cv_with_mod)*mod;
            }
            else {
                osc4_mod1_amount_with_cv_with_mod += osc4_mod1_amount_with_cv_with_mod*mod;
            }
            int osc4_mod1_amount_with_cv = (int)(MOD_AMT_MAX*osc4_mod1_amount_with_cv_with_mod + 0.5f);
            // Mod 2
            TJBox_Float32 osc4_mod2_amount_with_cv_with_mod = properties->osc4_mod2_amount_with_cv_filtered;
            mod = 0; //clip_bi(routing->destination_osc4_mod_2_amt_value(voice));
            if (mod > 0.0) {
                osc4_mod2_amount_with_cv_with_mod += (1.0f - osc4_mod2_amount_with_cv_with_mod)*mod;
            }
            else {
                osc4_mod2_amount_with_cv_with_mod += osc4_mod2_amount_with_cv_with_mod*mod;
            }
            int osc4_mod2_amount_with_cv = (int)(MOD_AMT_MAX*osc4_mod2_amount_with_cv_with_mod + 0.5f);
            // Mod 3
            TJBox_Float32 osc4_mod3_amount_with_cv_with_mod = properties->osc4_mod3_amount_with_cv_filtered;
            mod = 0; //clip_bi(routing->destination_osc4_mod_3_amt_value(voice));
            if (mod > 0.0) {
                osc4_mod3_amount_with_cv_with_mod += (1.0f - osc4_mod3_amount_with_cv_with_mod)*mod;
            }
            else {
                osc4_mod3_amount_with_cv_with_mod += osc4_mod3_amount_with_cv_with_mod*mod;
            }
            int osc4_mod3_amount_with_cv = (int)(MOD_AMT_MAX*osc4_mod3_amount_with_cv_with_mod + 0.5f);
            
            // EQ
            TJBox_Float32 osc1_eq_offset_with_mod = clip(properties->osc1_eq_offset_filtered /*+ (127.0f/24/5/2/(5.0f/4.0f))*routing->destination_osc1_eq_offset_value(voice)*/);
            TJBox_Float32 osc2_eq_offset_with_mod = clip(properties->osc2_eq_offset_filtered /*+ (127.0f/24/5/2/(5.0f/4.0f))*routing->destination_osc2_eq_offset_value(voice)*/);
            TJBox_Float32 osc3_eq_offset_with_mod = clip(properties->osc3_eq_offset_filtered /*+ (127.0f/24/5/2/(5.0f/4.0f))*routing->destination_osc3_eq_offset_value(voice)*/);
            TJBox_Float32 osc4_eq_offset_with_mod = clip(properties->osc4_eq_offset_filtered /*+ (127.0f/24/5/2/(5.0f/4.0f))*routing->destination_osc4_eq_offset_value(voice)*/);
            int osc1_eq_offset = (int)(MOD_AMT_MAX*osc1_eq_offset_with_mod + 0.5f);
            int osc2_eq_offset = (int)(MOD_AMT_MAX*osc2_eq_offset_with_mod + 0.5f);
            int osc3_eq_offset = (int)(MOD_AMT_MAX*osc3_eq_offset_with_mod + 0.5f);
            int osc4_eq_offset = (int)(MOD_AMT_MAX*osc4_eq_offset_with_mod + 0.5f);
            TJBox_Float32 osc1_eq_depth_with_mod = clip(properties->osc1_eq_depth_filtered /*+ routing->destination_osc1_eq_depth_value(voice)*/);
            TJBox_Float32 osc2_eq_depth_with_mod = clip(properties->osc2_eq_depth_filtered /*+ routing->destination_osc2_eq_depth_value(voice)*/);
            TJBox_Float32 osc3_eq_depth_with_mod = clip(properties->osc3_eq_depth_filtered /*+ routing->destination_osc3_eq_depth_value(voice)*/);
            TJBox_Float32 osc4_eq_depth_with_mod = clip(properties->osc4_eq_depth_filtered /*+ routing->destination_osc4_eq_depth_value(voice)*/);
            int osc1_eq_depth = (int)(MOD_AMT_MAX*osc1_eq_depth_with_mod + 0.5f);
            int osc2_eq_depth = (int)(MOD_AMT_MAX*osc2_eq_depth_with_mod + 0.5f);
            int osc3_eq_depth = (int)(MOD_AMT_MAX*osc3_eq_depth_with_mod + 0.5f);
            int osc4_eq_depth = (int)(MOD_AMT_MAX*osc4_eq_depth_with_mod + 0.5f);
            
            int positions[4] = {osc1_wavetable_position, osc2_wavetable_position, osc3_wavetable_position, osc4_wavetable_position};
			int densities[4] = {properties->osc1_unison_density_value, properties->osc2_unison_density_value, properties->osc3_unison_density_value, properties->osc4_unison_density_value};
            int mod1_selects[4] = {properties->osc1_mod1_select, properties->osc2_mod1_select, properties->osc3_mod1_select, properties->osc4_mod1_select};
			int mod2_selects[4] = {properties->osc1_mod2_select, properties->osc2_mod2_select, properties->osc3_mod2_select, properties->osc4_mod2_select};
			int mod3_selects[4] = {properties->osc1_mod3_select, properties->osc2_mod3_select, properties->osc3_mod3_select, properties->osc4_mod3_select};
			int mod1_amts[4] = {osc1_mod1_amount_with_cv, osc2_mod1_amount_with_cv, osc3_mod1_amount_with_cv, osc4_mod1_amount_with_cv};
            int mod2_amts[4] = {osc1_mod2_amount_with_cv, osc2_mod2_amount_with_cv, osc3_mod2_amount_with_cv, osc4_mod2_amount_with_cv};
            int mod3_amts[4] = {osc1_mod3_amount_with_cv, osc2_mod3_amount_with_cv, osc3_mod3_amount_with_cv, osc4_mod3_amount_with_cv};
            int eq_offsets[4] = {osc1_eq_offset, osc2_eq_offset, osc3_eq_offset, osc4_eq_offset};
            int eq_depths[4] = {osc1_eq_depth, osc2_eq_depth, osc3_eq_depth, osc4_eq_depth};
            bool cross_fade = wavetables->load_waveforms(voice, densities, frequencies, positions, mod1_selects, mod2_selects, mod3_selects, mod1_amts, mod2_amts, mod3_amts, eq_offsets, eq_depths);
            if (cross_fade && !force_update) {
                //WriteDebug("cross fade! position = %d, mod1_amt = %d, mod2_amt = %d, mod3_amt = %d\n", positions[0], mod1_amts[0], mod2_amts[0], mod3_amts[0]);
                cross_fade_counter = 0;
            }
            
            if (force_update) {
                // Frequency
                for (int uni = 0; uni < OSC1_UNISON_DENSITY_MAX; uni++) {
                    frequencies_filtered[uni] = frequencies[uni];
                }
                
                // Mix
                mix_vec_filtered = mix_vec;
            }
            
            TJBox_Float32 iir_new = 0.01f/(properties->oversampling+1);
            float4x32 iir_new_vec_tmp = {iir_new, iir_new, iir_new, iir_new};
            iir_new_vec = iir_new_vec_tmp;
            iir_old_vec = ones - iir_new_vec;
            // end slow rate
        }

        // fast rate
        
        // Mix
        TJBox_Float32 mix_1 = osc1_level_mod*properties->osc1_mix_filtered;
        mix_1 = mix_1*mix_1*mix_1;
        TJBox_Float32 mix_2 = osc2_level_mod*properties->osc2_mix_filtered;
        mix_2 = mix_2*mix_2*mix_2;
        TJBox_Float32 mix_3 = osc3_level_mod*properties->osc3_mix_filtered;
        mix_3 = mix_3*mix_3*mix_3;
        TJBox_Float32 mix_4 = osc4_level_mod*properties->osc4_mix_filtered;
        mix_4 = mix_4*mix_4*mix_4;
        float4x32 mix_vec_tmp = {mix_1, mix_2, mix_3, mix_4};
        mix_vec = mix_vec_tmp;
        
        TJBox_Float32 osc1_unison_spread_filtered = clip(properties->osc1_unison_spread_filtered + osc1_unison_spread_mod);
        TJBox_Float32 osc2_unison_spread_filtered = clip(properties->osc2_unison_spread_filtered + osc2_unison_spread_mod);
        TJBox_Float32 osc3_unison_spread_filtered = clip(properties->osc3_unison_spread_filtered + osc3_unison_spread_mod);
        TJBox_Float32 osc4_unison_spread_filtered = clip(properties->osc4_unison_spread_filtered + osc4_unison_spread_mod);
        TJBox_Float32 osc1_unison_blend_filtered = clip(properties->osc1_unison_blend_filtered + osc1_unison_blend_mod);
        TJBox_Float32 osc2_unison_blend_filtered = clip(properties->osc2_unison_blend_filtered + osc2_unison_blend_mod);
        TJBox_Float32 osc3_unison_blend_filtered = clip(properties->osc3_unison_blend_filtered + osc3_unison_blend_mod);
        TJBox_Float32 osc4_unison_blend_filtered = clip(properties->osc4_unison_blend_filtered + osc4_unison_blend_mod);

        // Spread
        // OSC 1
        if (osc1_unison_spread_filtered != osc1_unison_spread_filtered_prev || osc1_unison_blend_filtered != osc1_unison_blend_filtered_prev) {
            TJBox_Float32 pan_offsets[OSC1_UNISON_DENSITY_MAX];
            if (properties->osc1_unison_density_value == 1) {
				for (int uni = 0; uni < OSC1_UNISON_DENSITY_MAX; uni++) {
					pan_offsets[uni] = 0.0;
				}
            }
            else if (properties->osc1_unison_density_value % 2) { // odd density
                pan_offsets[0] = 0.0;
                int sign = 1;
                for (int uni = 1; uni < OSC1_UNISON_DENSITY_MAX; uni+=2) {
                    pan_offsets[uni+0] = +sign*(uni+1.0f)/(properties->osc1_unison_density_value-1);
					if (uni < OSC1_UNISON_DENSITY_MAX-1) {
						pan_offsets[uni+1] = -sign*(uni+1.0f)/(properties->osc1_unison_density_value-1);
					}
                    if (properties->osc1_unison_tuning <= OSC1_UNISON_TUNING_CUBE) {
                        sign *= -1;
                    }
                }
            }
            else { // even density
                int sign = 1;
                for (int uni = 0; uni < OSC1_UNISON_DENSITY_MAX; uni+=2) {
                    pan_offsets[uni+0] = +sign*(uni+2.0f)/properties->osc1_unison_density_value;
                    pan_offsets[uni+1] = -sign*(uni+2.0f)/properties->osc1_unison_density_value;
                    if (properties->osc1_unison_tuning <= OSC1_UNISON_TUNING_CUBE) {
                        sign *= -1;
                    }
                }
            }
            for (int uni = 0; uni < OSC1_UNISON_DENSITY_MAX; uni++) {
                spread_left_mult[uni][OSC1]  = 0.5f + 0.5f*osc1_unison_spread_filtered*pan_offsets[uni];
                spread_right_mult[uni][OSC1] = 0.5f - 0.5f*osc1_unison_spread_filtered*pan_offsets[uni];
                if (properties->osc1_unison_density_value > 2) {
                    spread_left_mult[uni][OSC1] /= (1.0f + 0.5f*osc1_unison_blend_filtered*osc1_unison_spread_filtered);
                    spread_right_mult[uni][OSC1] /= (1.0f + 0.5f*osc1_unison_blend_filtered*osc1_unison_spread_filtered);
                }
                else if (properties->osc1_unison_density_value > 1) {
                    spread_left_mult[uni][OSC1] /= (1.0f + 0.5f*osc1_unison_spread_filtered);
                    spread_right_mult[uni][OSC1] /= (1.0f + 0.5f*osc1_unison_spread_filtered);
                }
            }
            osc1_unison_spread_filtered_prev = properties->osc1_unison_spread_filtered;
        }
    
        // OSC 2
        if (osc2_unison_spread_filtered != osc2_unison_spread_filtered_prev || osc2_unison_blend_filtered != osc2_unison_blend_filtered_prev) {
            TJBox_Float32 pan_offsets[OSC2_UNISON_DENSITY_MAX];
            if (properties->osc2_unison_density_value == 1) {
				for (int uni = 0; uni < OSC2_UNISON_DENSITY_MAX; uni++) {
					pan_offsets[uni] = 0.0;
				}
            }
            else if (properties->osc2_unison_density_value % 2) { // odd density
                pan_offsets[0] = 0.0;
                int sign = 1;
                for (int uni = 1; uni < OSC2_UNISON_DENSITY_MAX; uni+=2) {
                    pan_offsets[uni+0] = +sign*(uni+1.0f)/(properties->osc2_unison_density_value-1);
					if (uni < OSC2_UNISON_DENSITY_MAX-1) {
						pan_offsets[uni+1] = -sign*(uni+1.0f)/(properties->osc2_unison_density_value-1);
					}
                    if (properties->osc2_unison_tuning <= OSC2_UNISON_TUNING_CUBE) {
                        sign *= -1;
                    }
                }
            }
            else { // even density
                int sign = 1;
                for (int uni = 0; uni < OSC2_UNISON_DENSITY_MAX; uni+=2) {
                    pan_offsets[uni+0] = +sign*(uni+2.0f)/properties->osc2_unison_density_value;
                    pan_offsets[uni+1] = -sign*(uni+2.0f)/properties->osc2_unison_density_value;
                    if (properties->osc2_unison_tuning <= OSC2_UNISON_TUNING_CUBE) {
                        sign *= -1;
                    }
                }
            }
            for (int uni = 0; uni < OSC2_UNISON_DENSITY_MAX; uni++) {
                spread_left_mult[uni][OSC2]  = 0.5f + 0.5f*osc2_unison_spread_filtered*pan_offsets[uni];
                spread_right_mult[uni][OSC2] = 0.5f - 0.5f*osc2_unison_spread_filtered*pan_offsets[uni];
                if (properties->osc2_unison_density_value > 2) {
                    spread_left_mult[uni][OSC2] /= (1.0f + 0.5f*osc2_unison_blend_filtered*osc2_unison_spread_filtered);
                    spread_right_mult[uni][OSC2] /= (1.0f + 0.5f*osc2_unison_blend_filtered*osc2_unison_spread_filtered);
                }
                else if (properties->osc2_unison_density_value > 1) {
                    spread_left_mult[uni][OSC2] /= (1.0f + 0.5f*osc2_unison_spread_filtered);
                    spread_right_mult[uni][OSC2] /= (1.0f + 0.5f*osc2_unison_spread_filtered);
                }
            }
            osc2_unison_spread_filtered_prev = properties->osc2_unison_spread_filtered;
        }
        
        // OSC 3
        if (osc3_unison_spread_filtered != osc3_unison_spread_filtered_prev || osc3_unison_blend_filtered != osc3_unison_blend_filtered_prev) {
            TJBox_Float32 pan_offsets[OSC3_UNISON_DENSITY_MAX];
            if (properties->osc3_unison_density_value == 1) {
				for (int uni = 0; uni < OSC3_UNISON_DENSITY_MAX; uni++) {
					pan_offsets[uni] = 0.0;
				}
            }
            else if (properties->osc3_unison_density_value % 2) { // odd density
                pan_offsets[0] = 0.0;
                int sign = 1;
                for (int uni = 1; uni < OSC3_UNISON_DENSITY_MAX; uni+=2) {
                    pan_offsets[uni+0] = +sign*(uni+1.0f)/(properties->osc3_unison_density_value-1);
					if (uni < OSC3_UNISON_DENSITY_MAX-1) {
						pan_offsets[uni+1] = -sign*(uni+1.0f)/(properties->osc3_unison_density_value-1);
					}
                    if (properties->osc3_unison_tuning <= OSC3_UNISON_TUNING_CUBE) {
                        sign *= -1;
                    }
                }
            }
            else { // even density
                int sign = 1;
                for (int uni = 0; uni < OSC3_UNISON_DENSITY_MAX; uni+=2) {
                    pan_offsets[uni+0] = +sign*(uni+2.0f)/properties->osc3_unison_density_value;
                    pan_offsets[uni+1] = -sign*(uni+2.0f)/properties->osc3_unison_density_value;
                    if (properties->osc3_unison_tuning <= OSC3_UNISON_TUNING_CUBE) {
                        sign *= -1;
                    }
                }
            }
            for (int uni = 0; uni < OSC3_UNISON_DENSITY_MAX; uni++) {
                spread_left_mult[uni][OSC3]  = 0.5f + 0.5f*osc3_unison_spread_filtered*pan_offsets[uni];
                spread_right_mult[uni][OSC3] = 0.5f - 0.5f*osc3_unison_spread_filtered*pan_offsets[uni];
                if (properties->osc3_unison_density_value > 2) {
                    spread_left_mult[uni][OSC3] /= (1.0f + 0.5f*osc3_unison_blend_filtered*osc3_unison_spread_filtered);
                    spread_right_mult[uni][OSC3] /= (1.0f + 0.5f*osc3_unison_blend_filtered*osc3_unison_spread_filtered);
                }
                else if (properties->osc3_unison_density_value > 1) {
                    spread_left_mult[uni][OSC3] /= (1.0f + 0.5f*osc3_unison_spread_filtered);
                    spread_right_mult[uni][OSC3] /= (1.0f + 0.5f*osc3_unison_spread_filtered);
                }
            }
            osc3_unison_spread_filtered_prev = properties->osc3_unison_spread_filtered;
        }
        
        // OSC 4
        if (osc4_unison_spread_filtered != osc4_unison_spread_filtered_prev || osc4_unison_blend_filtered != osc4_unison_blend_filtered_prev) {
            TJBox_Float32 pan_offsets[OSC4_UNISON_DENSITY_MAX];
            if (properties->osc4_unison_density_value == 1) {
				for (int uni = 0; uni < OSC4_UNISON_DENSITY_MAX; uni++) {
					pan_offsets[uni] = 0.0;
				}
            }
            else if (properties->osc4_unison_density_value % 2) { // odd density
                pan_offsets[0] = 0.0;
                int sign = 1;
                for (int uni = 1; uni < OSC4_UNISON_DENSITY_MAX; uni+=2) {
                    pan_offsets[uni+0] = +sign*(uni+1.0f)/(properties->osc4_unison_density_value-1);
					if (uni < OSC4_UNISON_DENSITY_MAX-1) {
						pan_offsets[uni+1] = -sign*(uni+1.0f)/(properties->osc4_unison_density_value-1);
					}
                    if (properties->osc4_unison_tuning <= OSC4_UNISON_TUNING_CUBE) {
                        sign *= -1;
                    }
                }
            }
            else { // even density
                int sign = 1;
                for (int uni = 0; uni < OSC4_UNISON_DENSITY_MAX; uni+=2) {
                    pan_offsets[uni+0] = +sign*(uni+2.0f)/properties->osc4_unison_density_value;
                    pan_offsets[uni+1] = -sign*(uni+2.0f)/properties->osc4_unison_density_value;
                    if (properties->osc4_unison_tuning <= OSC4_UNISON_TUNING_CUBE) {
                        sign *= -1;
                    }
                }
            }
            for (int uni = 0; uni < OSC4_UNISON_DENSITY_MAX; uni++) {
                spread_left_mult[uni][OSC4]  = 0.5f + 0.5f*osc4_unison_spread_filtered*pan_offsets[uni];
                spread_right_mult[uni][OSC4] = 0.5f - 0.5f*osc4_unison_spread_filtered*pan_offsets[uni];
                if (properties->osc4_unison_density_value > 2) {
                    spread_left_mult[uni][OSC4] /= (1.0f + 0.5f*osc4_unison_blend_filtered*osc4_unison_spread_filtered);
                    spread_right_mult[uni][OSC4] /= (1.0f + 0.5f*osc4_unison_blend_filtered*osc4_unison_spread_filtered);
                }
                else if (properties->osc4_unison_density_value > 1) {
                    spread_left_mult[uni][OSC4] /= (1.0f + 0.5f*osc4_unison_spread_filtered);
                    spread_right_mult[uni][OSC4] /= (1.0f + 0.5f*osc4_unison_spread_filtered);
                }
            }
            osc4_unison_spread_filtered_prev = properties->osc4_unison_spread_filtered;
        }
 
        // Blend
        // OSC 1
        if (osc1_unison_blend_filtered != osc1_unison_blend_filtered_prev) {
            if (properties->osc1_unison_density_value % 2) { // odd density
                for (int uni = 0; uni < OSC1_UNISON_DENSITY_MAX; uni++) {
                    if (uni < properties->osc1_unison_density_value) {
                        masks[uni][OSC1] = 1.0f/(1.0f + 0.05f*osc1_unison_blend_filtered*(properties->osc1_unison_density_value-1) + 0.3f*osc1_unison_blend_filtered);
                    }
                    else {
                        masks[uni][OSC1] = 0.0;
                    }
                    if (uni > 0) {
                        masks[uni][OSC1] *= osc1_unison_blend_filtered;
                    }
                }
            }
            else { // even density
                for (int uni = 0; uni < OSC1_UNISON_DENSITY_MAX; uni++) {
                    if (uni < properties->osc1_unison_density_value) {
                        masks[uni][OSC1] = 1.0f/(1.2f + 0.05f*osc1_unison_blend_filtered*(properties->osc1_unison_density_value-1) + 0.1f*osc1_unison_blend_filtered);
                    }
                    else {
                        masks[uni][OSC1] = 0.0;
                    }
                    if (uni > 1) {
                        masks[uni][OSC1] *= osc1_unison_blend_filtered;
                    }
                }
            }
            osc1_unison_blend_filtered_prev = osc1_unison_blend_filtered;
        }
        
        // OSC 2
        if (osc2_unison_blend_filtered != osc2_unison_blend_filtered_prev) {
            if (properties->osc2_unison_density_value % 2) { // odd density
                for (int uni = 0; uni < OSC2_UNISON_DENSITY_MAX; uni++) {
                    if (uni < properties->osc2_unison_density_value) {
                        masks[uni][OSC2] = 1.0f/(1.0f + 0.05f*osc2_unison_blend_filtered*(properties->osc2_unison_density_value-1) + 0.3f*osc2_unison_blend_filtered);
                    }
                    else {
                        masks[uni][OSC2] = 0.0;
                    }
                    if (uni > 0) {
                        masks[uni][OSC2] *= osc2_unison_blend_filtered;
                    }
                }
            }
            else { // even density
                for (int uni = 0; uni < OSC2_UNISON_DENSITY_MAX; uni++) {
                    if (uni < properties->osc2_unison_density_value) {
                        masks[uni][OSC2] = 1.0f/(1.2f + 0.05f*osc2_unison_blend_filtered*(properties->osc2_unison_density_value-1) + 0.1f*osc2_unison_blend_filtered);
                    }
                    else {
                        masks[uni][OSC2] = 0.0;
                    }
                    if (uni > 1) {
                        masks[uni][OSC2] *= osc2_unison_blend_filtered;
                    }
                }
            }
            osc2_unison_blend_filtered_prev = osc2_unison_blend_filtered;
        }
        
        // OSC 3
        if (osc3_unison_blend_filtered != osc3_unison_blend_filtered_prev) {
            if (properties->osc3_unison_density_value % 2) { // odd density
                for (int uni = 0; uni < OSC3_UNISON_DENSITY_MAX; uni++) {
                    if (uni < properties->osc3_unison_density_value) {
                        masks[uni][OSC3] = 1.0f/(1.0f + 0.05f*osc3_unison_blend_filtered*(properties->osc3_unison_density_value-1) + 0.3f*osc3_unison_blend_filtered);
                    }
                    else {
                        masks[uni][OSC3] = 0.0;
                    }
                    if (uni > 0) {
                        masks[uni][OSC3] *= osc3_unison_blend_filtered;
                    }
                }
            }
            else { // even density
                for (int uni = 0; uni < OSC3_UNISON_DENSITY_MAX; uni++) {
                    if (uni < properties->osc3_unison_density_value) {
                        masks[uni][OSC3] = 1.0f/(1.2f + 0.05f*osc3_unison_blend_filtered*(properties->osc3_unison_density_value-1) + 0.1f*osc3_unison_blend_filtered);
                    }
                    else {
                        masks[uni][OSC3] = 0.0;
                    }
                    if (uni > 1) {
                        masks[uni][OSC3] *= osc3_unison_blend_filtered;
                    }
                }
            }
            osc3_unison_blend_filtered_prev = osc3_unison_blend_filtered;
        }
        
        // OSC 4
        if (osc4_unison_blend_filtered != osc4_unison_blend_filtered_prev) {
            if (properties->osc4_unison_density_value % 2) { // odd density
                for (int uni = 0; uni < OSC4_UNISON_DENSITY_MAX; uni++) {
                    if (uni < properties->osc4_unison_density_value) {
                        masks[uni][OSC4] = 1.0f/(1.0f + 0.05f*osc4_unison_blend_filtered*(properties->osc4_unison_density_value-1) + 0.3f*osc4_unison_blend_filtered);
                    }
                    else {
                        masks[uni][OSC4] = 0.0;
                    }
                    if (uni > 0) {
                        masks[uni][OSC4] *= osc4_unison_blend_filtered;
                    }
                }
            }
            else { // even density
                for (int uni = 0; uni < OSC4_UNISON_DENSITY_MAX; uni++) {
                    if (uni < properties->osc4_unison_density_value) {
                        masks[uni][OSC4] = 1.0f/(1.2f + 0.05f*osc4_unison_blend_filtered*(properties->osc4_unison_density_value-1) + 0.1f*osc4_unison_blend_filtered);
                    }
                    else {
                        masks[uni][OSC4] = 0.0;
                    }
                    if (uni > 1) {
                        masks[uni][OSC4] *= osc4_unison_blend_filtered;
                    }
                }
            }
            osc4_unison_blend_filtered_prev = osc4_unison_blend_filtered;
        }
        
        float4x32 osc_mod3_amount_with_cv_with_mod = zeros;
        osc_mod3_amount_with_cv_with_mod[OSC1] = properties->osc1_mod3_amount_with_cv_filtered;
        osc_mod3_amount_with_cv_with_mod[OSC2] = properties->osc2_mod3_amount_with_cv_filtered;
        osc_mod3_amount_with_cv_with_mod[OSC3] = properties->osc3_mod3_amount_with_cv_filtered;
        osc_mod3_amount_with_cv_with_mod[OSC4] = properties->osc4_mod3_amount_with_cv_filtered;
        if (linear_fm_used || rm_used || pluck_used) {
            TJBox_Float32 mod;
            // Osc 1 Mod 3
            mod = 0; //clip_bi(routing->destination_osc1_mod_3_amt_value(voice));
            if (mod > 0.0) {
                osc_mod3_amount_with_cv_with_mod[OSC1] += (1.0f - osc_mod3_amount_with_cv_with_mod[OSC1])*mod;
            }
            else {
                osc_mod3_amount_with_cv_with_mod[OSC1] += osc_mod3_amount_with_cv_with_mod[OSC1]*mod;
            }
            // Osc 2 Mod 3
            mod = 0; //clip_bi(routing->destination_osc2_mod_3_amt_value(voice));
            if (mod > 0.0) {
                osc_mod3_amount_with_cv_with_mod[OSC2] += (1.0f - osc_mod3_amount_with_cv_with_mod[OSC2])*mod;
            }
            else {
                osc_mod3_amount_with_cv_with_mod[OSC2] += osc_mod3_amount_with_cv_with_mod[OSC2]*mod;
            }
            // Osc 3 Mod 3
            mod = 0; //clip_bi(routing->destination_osc3_mod_3_amt_value(voice));
            if (mod > 0.0) {
                osc_mod3_amount_with_cv_with_mod[OSC3] += (1.0f - osc_mod3_amount_with_cv_with_mod[OSC3])*mod;
            }
            else {
                osc_mod3_amount_with_cv_with_mod[OSC3] += osc_mod3_amount_with_cv_with_mod[OSC3]*mod;
            }
            // Osc 4 Mod 3
            mod = 0; //clip_bi(routing->destination_osc4_mod_3_amt_value(voice));
            if (mod > 0.0) {
                osc_mod3_amount_with_cv_with_mod[OSC4] += (1.0f - osc_mod3_amount_with_cv_with_mod[OSC4])*mod;
            }
            else {
                osc_mod3_amount_with_cv_with_mod[OSC4] += osc_mod3_amount_with_cv_with_mod[OSC4]*mod;
            }
            if (force_update) {
                osc_mod3_amount_with_cv_with_mod_filtered = osc_mod3_amount_with_cv_with_mod;
            }
            else {
                osc_mod3_amount_with_cv_with_mod_filtered = iir_old_vec*osc_mod3_amount_with_cv_with_mod_filtered + iir_new_vec*osc_mod3_amount_with_cv_with_mod;
            }
        }
        
        // Linear FM
        float4x32 fm_phase = zeros;
        
        if (linear_fm_used) {
            if (properties->osc1_mod3_select == OSC1_MOD3_SELECT_FM_1) {
                fm_phase[OSC1] = 2.0f*osc_mod3_amount_with_cv_with_mod_filtered[OSC1]*output_for_fm_rm[OSC1];
                fm_phase[OSC1] *= 0.068f;
            }
            else if (properties->osc1_mod3_select == OSC1_MOD3_SELECT_FM_2) {
                fm_phase[OSC1] = 2.0f*osc_mod3_amount_with_cv_with_mod_filtered[OSC1]*output_for_fm_rm[OSC2];
            }
            else if (properties->osc1_mod3_select == OSC1_MOD3_SELECT_FM_3) {
                fm_phase[OSC1] = 2.0f*osc_mod3_amount_with_cv_with_mod_filtered[OSC1]*output_for_fm_rm[OSC3];
            }
            else if (properties->osc1_mod3_select == OSC1_MOD3_SELECT_FM_4) {
                fm_phase[OSC1] = 2.0f*osc_mod3_amount_with_cv_with_mod_filtered[OSC1]*output_for_fm_rm[OSC4];
            }
            
            if (properties->osc2_mod3_select == OSC1_MOD3_SELECT_FM_1) {
                fm_phase[OSC2] = 2.0f*osc_mod3_amount_with_cv_with_mod_filtered[OSC2]*output_for_fm_rm[OSC1];
            }
            else if (properties->osc2_mod3_select == OSC2_MOD3_SELECT_FM_2) {
                fm_phase[OSC2] = 2.0f*osc_mod3_amount_with_cv_with_mod_filtered[OSC2]*output_for_fm_rm[OSC2];
                fm_phase[OSC2] *= 0.068f;
            }
            else if (properties->osc2_mod3_select == OSC2_MOD3_SELECT_FM_3) {
                fm_phase[OSC2] = 2.0f*osc_mod3_amount_with_cv_with_mod_filtered[OSC2]*output_for_fm_rm[OSC3];
            }
            else if (properties->osc2_mod3_select == OSC2_MOD3_SELECT_FM_4) {
                fm_phase[OSC2] = 2.0f*osc_mod3_amount_with_cv_with_mod_filtered[OSC2]*output_for_fm_rm[OSC4];
            }
            
            if (properties->osc3_mod3_select == OSC3_MOD3_SELECT_FM_1) {
                fm_phase[OSC3] = 2.0f*osc_mod3_amount_with_cv_with_mod_filtered[OSC3]*output_for_fm_rm[OSC1];
            }
            else if (properties->osc3_mod3_select == OSC3_MOD3_SELECT_FM_2) {
                fm_phase[OSC3] = 2.0f*osc_mod3_amount_with_cv_with_mod_filtered[OSC3]*output_for_fm_rm[OSC2];
            }
            else if (properties->osc3_mod3_select == OSC3_MOD3_SELECT_FM_3) {
                fm_phase[OSC3] = 2.0f*osc_mod3_amount_with_cv_with_mod_filtered[OSC3]*output_for_fm_rm[OSC3];
                fm_phase[OSC3] *= 0.068f;
            }
            else if (properties->osc3_mod3_select == OSC3_MOD3_SELECT_FM_4) {
                fm_phase[OSC3] = 2.0f*osc_mod3_amount_with_cv_with_mod_filtered[OSC3]*output_for_fm_rm[OSC4];
            }
            
            if (properties->osc4_mod3_select == OSC4_MOD3_SELECT_FM_1) {
                fm_phase[OSC4] = 2.0f*osc_mod3_amount_with_cv_with_mod_filtered[OSC4]*output_for_fm_rm[OSC1];
            }
            else if (properties->osc4_mod3_select == OSC4_MOD3_SELECT_FM_2) {
                fm_phase[OSC4] = 2.0f*osc_mod3_amount_with_cv_with_mod_filtered[OSC4]*output_for_fm_rm[OSC2];
            }
            else if (properties->osc4_mod3_select == OSC4_MOD3_SELECT_FM_3) {
                fm_phase[OSC4] = 2.0f*osc_mod3_amount_with_cv_with_mod_filtered[OSC4]*output_for_fm_rm[OSC3];
            }
            else if (properties->osc3_mod3_select == OSC3_MOD3_SELECT_FM_4) {
                fm_phase[OSC4] = 2.0f*osc_mod3_amount_with_cv_with_mod_filtered[OSC4]*output_for_fm_rm[OSC4];
                fm_phase[OSC4] *= 0.068f;
            }
            
            if (fm_phase[OSC1] < -32.0f) {
                fm_phase[OSC1] = -32.0f;
            }
            else if (fm_phase[OSC1] > 32.0f) {
                fm_phase[OSC1] = 32.0f;
            }
            if (fm_phase[OSC2] < -32.0f) {
                fm_phase[OSC2] = -32.0f;
            }
            else if (fm_phase[OSC2] > 32.0f) {
                fm_phase[OSC2] = 32.0f;
            }
            if (fm_phase[OSC3] < -32.0f) {
                fm_phase[OSC3] = -32.0f;
            }
            else if (fm_phase[OSC3] > 32.0f) {
                fm_phase[OSC3] = 32.0f;
            }
            if (fm_phase[OSC4] < -32.0f) {
                fm_phase[OSC4] = -32.0f;
            }
            else if (fm_phase[OSC4] > 32.0f) {
                fm_phase[OSC4] = 32.0f;
            }
        }

        // RM
        float4x32 rm_amp = ones;
        
        if (rm_used) {
            if (properties->osc1_mod3_select == OSC1_MOD3_SELECT_RM_1) {
                rm_amp[OSC1] = 1.0f - osc_mod3_amount_with_cv_with_mod_filtered[OSC1] + 1.0f*osc_mod3_amount_with_cv_with_mod_filtered[OSC1]*output_for_fm_rm[OSC1];
            }
            else if (properties->osc1_mod3_select == OSC1_MOD3_SELECT_RM_2) {
                rm_amp[OSC1] = 1.0f - osc_mod3_amount_with_cv_with_mod_filtered[OSC1] + 1.0f*osc_mod3_amount_with_cv_with_mod_filtered[OSC1]*output_for_fm_rm[OSC2];
            }
            else if (properties->osc1_mod3_select == OSC1_MOD3_SELECT_RM_3) {
                rm_amp[OSC1] = 1.0f - osc_mod3_amount_with_cv_with_mod_filtered[OSC1] + 1.0f*osc_mod3_amount_with_cv_with_mod_filtered[OSC1]*output_for_fm_rm[OSC3];
            }
            else if (properties->osc1_mod3_select == OSC1_MOD3_SELECT_RM_4) {
                rm_amp[OSC1] = 1.0f - osc_mod3_amount_with_cv_with_mod_filtered[OSC1] + 1.0f*osc_mod3_amount_with_cv_with_mod_filtered[OSC1]*output_for_fm_rm[OSC4];
            }
            
            if (properties->osc2_mod3_select == OSC2_MOD3_SELECT_RM_1) {
                rm_amp[OSC2] = 1.0f - osc_mod3_amount_with_cv_with_mod_filtered[OSC2] + 1.0f*osc_mod3_amount_with_cv_with_mod_filtered[OSC2]*output_for_fm_rm[OSC1];
            }
            else if (properties->osc2_mod3_select == OSC2_MOD3_SELECT_RM_2) {
                rm_amp[OSC2] = 1.0f - osc_mod3_amount_with_cv_with_mod_filtered[OSC2] + 1.0f*osc_mod3_amount_with_cv_with_mod_filtered[OSC2]*output_for_fm_rm[OSC2];
            }
            else if (properties->osc2_mod3_select == OSC2_MOD3_SELECT_RM_3) {
                rm_amp[OSC2] = 1.0f - osc_mod3_amount_with_cv_with_mod_filtered[OSC2] + 1.0f*osc_mod3_amount_with_cv_with_mod_filtered[OSC2]*output_for_fm_rm[OSC3];
            }
            else if (properties->osc2_mod3_select == OSC2_MOD3_SELECT_RM_4) {
                rm_amp[OSC2] = 1.0f - osc_mod3_amount_with_cv_with_mod_filtered[OSC2] + 1.0f*osc_mod3_amount_with_cv_with_mod_filtered[OSC2]*output_for_fm_rm[OSC4];
            }
            
            if (properties->osc3_mod3_select == OSC3_MOD3_SELECT_RM_1) {
                rm_amp[OSC3] = 1.0f - osc_mod3_amount_with_cv_with_mod_filtered[OSC3] + 1.0f*osc_mod3_amount_with_cv_with_mod_filtered[OSC3]*output_for_fm_rm[OSC1];
            }
            else if (properties->osc3_mod3_select == OSC3_MOD3_SELECT_RM_2) {
                rm_amp[OSC3] = 1.0f - osc_mod3_amount_with_cv_with_mod_filtered[OSC3] + 1.0f*osc_mod3_amount_with_cv_with_mod_filtered[OSC3]*output_for_fm_rm[OSC2];
            }
            else if (properties->osc3_mod3_select == OSC3_MOD3_SELECT_RM_3) {
                rm_amp[OSC3] = 1.0f - osc_mod3_amount_with_cv_with_mod_filtered[OSC3] + 1.0f*osc_mod3_amount_with_cv_with_mod_filtered[OSC3]*output_for_fm_rm[OSC3];
            }
            else if (properties->osc3_mod3_select == OSC3_MOD3_SELECT_RM_4) {
                rm_amp[OSC3] = 1.0f - osc_mod3_amount_with_cv_with_mod_filtered[OSC3] + 1.0f*osc_mod3_amount_with_cv_with_mod_filtered[OSC3]*output_for_fm_rm[OSC4];
            }
            
            if (properties->osc4_mod3_select == OSC4_MOD3_SELECT_RM_1) {
                rm_amp[OSC4] = 1.0f - osc_mod3_amount_with_cv_with_mod_filtered[OSC4] + 1.0f*osc_mod3_amount_with_cv_with_mod_filtered[OSC4]*output_for_fm_rm[OSC1];
            }
            else if (properties->osc4_mod3_select == OSC4_MOD3_SELECT_RM_2) {
                rm_amp[OSC4] = 1.0f - osc_mod3_amount_with_cv_with_mod_filtered[OSC4] + 1.0f*osc_mod3_amount_with_cv_with_mod_filtered[OSC4]*output_for_fm_rm[OSC2];
            }
            else if (properties->osc4_mod3_select == OSC4_MOD3_SELECT_RM_3) {
                rm_amp[OSC4] = 1.0f - osc_mod3_amount_with_cv_with_mod_filtered[OSC4] + 1.0f*osc_mod3_amount_with_cv_with_mod_filtered[OSC4]*output_for_fm_rm[OSC3];
            }
            else if (properties->osc4_mod3_select == OSC3_MOD3_SELECT_RM_4) {
                rm_amp[OSC4] = 1.0f - osc_mod3_amount_with_cv_with_mod_filtered[OSC4] + 1.0f*osc_mod3_amount_with_cv_with_mod_filtered[OSC4]*output_for_fm_rm[OSC4];
            }
        }
        
        TJBox_Float32 osc1_noise_filtered_with_mod = clip(properties->osc1_noise_filtered /*+ routing->destination_osc1_noise_amt_value(voice)*/);
        TJBox_Float32 osc2_noise_filtered_with_mod = clip(properties->osc2_noise_filtered /*+ routing->destination_osc2_noise_amt_value(voice)*/);
        TJBox_Float32 osc3_noise_filtered_with_mod = clip(properties->osc3_noise_filtered /*+ routing->destination_osc3_noise_amt_value(voice)*/);
        TJBox_Float32 osc4_noise_filtered_with_mod = clip(properties->osc4_noise_filtered /*+ routing->destination_osc4_noise_amt_value(voice)*/);
        
        float4x32 raw_output[OSC1_UNISON_DENSITY_MAX];
        float4x32 raw_output_prev[OSC1_UNISON_DENSITY_MAX];
        
        if (oversample_factor == 1) {
            if (cross_fade_counter < OSC_UPDATE_DIVIDER) {
                output[0] = zeros;
                output[1] = zeros;
                wavetables->waveforms_tick_no_incr(voice, output, raw_output, x, fm_phase, rm_amp, &output_for_fm_rm, masks, max_unison_density, spread_left_mult, spread_right_mult);
                TJBox_Float32 cross_fader = (TJBox_Float32)cross_fade_counter/OSC_UPDATE_DIVIDER;
                float4x32 cross_fader_vec = {cross_fader, cross_fader, cross_fader, cross_fader};
                float4x32 output_prev[2];
                output_prev[0] = zeros;
                output_prev[1] = zeros;
                float4x32 output_for_fm_rm_prev = zeros;
                wavetables->waveforms_prev_tick(voice, output_prev, raw_output_prev, x, fm_phase, rm_amp, &output_for_fm_rm_prev, frequencies, frequencies_filtered, masks, max_unison_density, spread_left_mult, spread_right_mult);
                output[0] = cross_fader_vec*output[0] + (ones - cross_fader_vec)*output_prev[0];
                output[1] = cross_fader_vec*output[1] + (ones - cross_fader_vec)*output_prev[1];
                for (int uni = 0; uni < OSC1_UNISON_DENSITY_MAX; uni++) {
                    raw_output[uni] = cross_fader_vec*raw_output[uni] + (ones - cross_fader_vec)*raw_output_prev[uni];
                }
                output_for_fm_rm = cross_fader_vec*output_for_fm_rm + (ones - cross_fader_vec)*output_for_fm_rm_prev;
            }
            else {
                output[0] = zeros;
                output[1] = zeros;
                wavetables->waveforms_tick(voice, output, raw_output, x, fm_phase, rm_amp, &output_for_fm_rm, frequencies, frequencies_filtered, masks, max_unison_density, spread_left_mult, spread_right_mult);
            }
            if (linear_fm_used) {
                if (osc1_noise_filtered_with_mod > 0.0) {
                    output_for_fm_rm[OSC1] = (1.0 - osc1_noise_filtered_with_mod)*output_for_fm_rm[OSC1] + osc1_noise_filtered_with_mod*noise->tick();
                }
                if (osc2_noise_filtered_with_mod > 0.0) {
                    output_for_fm_rm[OSC2] = (1.0 - osc2_noise_filtered_with_mod)*output_for_fm_rm[OSC2] + osc2_noise_filtered_with_mod*noise->tick();
                }
                if (osc3_noise_filtered_with_mod > 0.0) {
                    output_for_fm_rm[OSC3] = (1.0 - osc3_noise_filtered_with_mod)*output_for_fm_rm[OSC3] + osc3_noise_filtered_with_mod*noise->tick();
                }
                if (osc4_noise_filtered_with_mod > 0.0) {
                    output_for_fm_rm[OSC4] = (1.0 - osc4_noise_filtered_with_mod)*output_for_fm_rm[OSC4] + osc4_noise_filtered_with_mod*noise->tick();
                }
            }
        }
        else {
            if (linear_fm_used) {
                fm_in_samples->pushSample(fm_phase);
                oversampler->upsample(fm_in_samples, fm_up_samples, oversample_factor);
            }
            if (rm_used) {
                rm_in_samples->pushSample(rm_amp);
                oversampler->upsample(rm_in_samples, rm_up_samples, oversample_factor);
            }
            for (int i = 0; i < oversample_factor; i++) {
                if (linear_fm_used) {
                    fm_phase = fm_up_samples->popSample();
                }
                if (rm_used) {
                    rm_amp = rm_up_samples->popSample();
                }
                if (properties->osc1_mod3_select == OSC1_MOD3_SELECT_FM_1) {
                    fm_phase[OSC1] = 2.0f*osc_mod3_amount_with_cv_with_mod_filtered[OSC1]*output_for_fm_rm[OSC1];
                    fm_phase[OSC1] *= 0.068f;
                }
                if (properties->osc2_mod3_select == OSC2_MOD3_SELECT_FM_2) {
                    fm_phase[OSC2] = 2.0f*osc_mod3_amount_with_cv_with_mod_filtered[OSC2]*output_for_fm_rm[OSC2];
                    fm_phase[OSC2] *= 0.068f;
                }
                if (properties->osc3_mod3_select == OSC3_MOD3_SELECT_FM_3) {
                    fm_phase[OSC3] = 2.0f*osc_mod3_amount_with_cv_with_mod_filtered[OSC3]*output_for_fm_rm[OSC3];
                    fm_phase[OSC3] *= 0.068f;
                }
                if (properties->osc4_mod3_select == OSC4_MOD3_SELECT_FM_4) {
                    fm_phase[OSC4] = 2.0f*osc_mod3_amount_with_cv_with_mod_filtered[OSC4]*output_for_fm_rm[OSC4];
                    fm_phase[OSC4] *= 0.068f;
                }
                if (cross_fade_counter < OSC_UPDATE_DIVIDER) {
                    output[0] = zeros;
                    output[1] = zeros;
                    wavetables->waveforms_tick_no_incr(voice, output, raw_output, x, fm_phase, rm_amp, &output_for_fm_rm, masks, max_unison_density, spread_left_mult, spread_right_mult);
                    TJBox_Float32 cross_fader = (TJBox_Float32)cross_fade_counter/OSC_UPDATE_DIVIDER;
                    float4x32 cross_fader_vec = {cross_fader, cross_fader, cross_fader, cross_fader};
                    float4x32 output_prev[2];
                    output_prev[0] = zeros;
                    output_prev[1] = zeros;
                    float4x32 output_for_fm_rm_prev = zeros;
                    wavetables->waveforms_prev_tick(voice, output_prev, raw_output_prev, x, fm_phase, rm_amp, &output_for_fm_rm_prev, frequencies, frequencies_filtered, masks, max_unison_density, spread_left_mult, spread_right_mult);
                    output[0] = cross_fader_vec*output[0] + (ones - cross_fader_vec)*output_prev[0];
                    output[1] = cross_fader_vec*output[1] + (ones - cross_fader_vec)*output_prev[1];
                    for (int uni = 0; uni < OSC1_UNISON_DENSITY_MAX; uni++) {
                        raw_output[uni] = cross_fader_vec*raw_output[uni] + (ones - cross_fader_vec)*raw_output_prev[uni];
                    }
                    output_for_fm_rm = cross_fader_vec*output_for_fm_rm + (ones - cross_fader_vec)*output_for_fm_rm_prev;
                }
                else {
                    output[0] = zeros;
                    output[1] = zeros;
                    wavetables->waveforms_tick(voice, output, raw_output, x, fm_phase, rm_amp, &output_for_fm_rm, frequencies, frequencies_filtered, masks, max_unison_density, spread_left_mult, spread_right_mult);
                }
                if (linear_fm_used) {
                    if (osc1_noise_filtered_with_mod > 0.0) {
                        output_for_fm_rm[OSC1] = (1.0 - osc1_noise_filtered_with_mod)*output_for_fm_rm[OSC1] + osc1_noise_filtered_with_mod*noise->tick();
                    }
                    if (osc2_noise_filtered_with_mod > 0.0) {
                        output_for_fm_rm[OSC2] = (1.0 - osc2_noise_filtered_with_mod)*output_for_fm_rm[OSC2] + osc2_noise_filtered_with_mod*noise->tick();
                    }
                    if (osc3_noise_filtered_with_mod > 0.0) {
                        output_for_fm_rm[OSC3] = (1.0 - osc3_noise_filtered_with_mod)*output_for_fm_rm[OSC3] + osc3_noise_filtered_with_mod*noise->tick();
                    }
                    if (osc4_noise_filtered_with_mod > 0.0) {
                        output_for_fm_rm[OSC4] = (1.0 - osc4_noise_filtered_with_mod)*output_for_fm_rm[OSC4] + osc4_noise_filtered_with_mod*noise->tick();
                    }
                }
                calc_samples[0]->pushSample(output[0]);
                calc_samples[1]->pushSample(output[1]);
            }
            oversampler->downsample(calc_samples[0], out_samples[0], oversample_factor);
            oversampler->downsample(calc_samples[1], out_samples[1], oversample_factor);
            output[0] = out_samples[0]->popSample();
            output[1] = out_samples[1]->popSample();
        }
        if (cross_fade_counter < OSC_UPDATE_DIVIDER) {
            cross_fade_counter++;
        }
        
        float4x32 density_scale_vec = {1.0f, 1.0f, 1.0f, 1.0f};
        float4x32 raw_noise[OSC1_UNISON_DENSITY_MAX];
        
        // Noise
        if (osc1_noise_filtered_with_mod > 0.0 || osc2_noise_filtered_with_mod > 0.0 || osc3_noise_filtered_with_mod > 0.0 || osc4_noise_filtered_with_mod > 0.0) {
            float4x32 noise_vec[2];
            noise_vec[0] = zeros;
            noise_vec[1] = zeros;
            for (int uni = 0; uni < max_unison_density; uni++) {
                float4x32 noise_sample_vec = {0.0, 0.0, 0.0, 0.0};
                if (uni < properties->osc1_unison_density_value) {
                    if (osc1_noise_filtered_with_mod > 0.0) {
                        noise_sample_vec[0] = noise->tick();
                    }
                    density_scale_vec[0] *= 0.97f;
                }
                if (uni < properties->osc2_unison_density_value) {
                    if (osc2_noise_filtered_with_mod > 0.0) {
                        noise_sample_vec[1] = noise->tick();
                    }
                    density_scale_vec[1] *= 0.97f;
                }
                if (uni < properties->osc3_unison_density_value) {
                    if (osc3_noise_filtered_with_mod > 0.0) {
                        noise_sample_vec[2] = noise->tick();
                    }
                    density_scale_vec[2] *= 0.97f;
                }
                if (uni < properties->osc4_unison_density_value) {
                    if (osc4_noise_filtered_with_mod > 0.0) {
                        noise_sample_vec[3] = noise->tick();
                    }
                    density_scale_vec[3] *= 0.97f;
                }
                raw_noise[uni] = noise_sample_vec;
                noise_vec[0] += spread_left_mult[uni]*noise_sample_vec;
                noise_vec[1] += spread_right_mult[uni]*noise_sample_vec;
            }
            //float4x32 noise_scale_vec = {0.707f, 0.707f, 0.707f, 0.707f};
            //noise_vec[0] *= noise_scale_vec;
            //noise_vec[1] *= noise_scale_vec;
            float4x32 noise_mix_vec = {0.0, 0.0, 0.0, 0.0};
            if (osc1_noise_filtered_with_mod > 0.0) {
                noise_mix_vec[0] = osc1_noise_filtered_with_mod;
            }
            if (osc2_noise_filtered_with_mod > 0.0) {
                noise_mix_vec[1] = osc2_noise_filtered_with_mod;
            }
            if (osc3_noise_filtered_with_mod > 0.0) {
                noise_mix_vec[2] = osc3_noise_filtered_with_mod;
            }
            if (osc4_noise_filtered_with_mod > 0.0) {
                noise_mix_vec[3] = osc4_noise_filtered_with_mod;
            }
            float4x32 ones_minus_noise_mix_vec = ones - noise_mix_vec;
            output[0] = ones_minus_noise_mix_vec*output[0] + noise_mix_vec*density_scale_vec*noise_vec[0];
            output[1] = ones_minus_noise_mix_vec*output[1] + noise_mix_vec*density_scale_vec*noise_vec[1];
        }
        
        output[0] *= density_scale_vec;
        output[1] *= density_scale_vec;
        
        /*
        // OSC 1 Karplus-Strong
        if (properties->osc1_mod3_select == OSC1_MOD3_SELECT_PLUCK) {
            TJBox_Float32 ks_output[2];
            ks_output[0] = 0.0;
            ks_output[1] = 0.0;
            
            if (new_note) {
                for (int uni = 0; uni < OSC1_UNISON_DENSITY_MAX; uni++) {
                    karplus_strong_counters[uni][OSC1] = 0;
                    karplus_strong_buffers[uni][OSC1]->clear();
                }
            }
            for (int uni = 0; uni < properties->osc1_unison_density_value; uni++) {
                TJBox_Float32 delay = 1.0f/frequencies[uni][OSC1];
                if (karplus_strong_counters[uni][OSC1] <= delay+1) {
                    TJBox_Float32 input = (1.0f - osc1_noise_filtered_with_mod)*raw_output[uni][OSC1] + osc1_noise_filtered_with_mod*1.5f*raw_noise[uni][OSC1];
                    karplus_strong_buffers[uni][OSC1]->pushSample(input);
                    karplus_strong_buffers[uni][OSC1]->popSample();
                    ks_output[0] += spread_left_mult[uni][OSC1]*input;
                    ks_output[1] += spread_right_mult[uni][OSC1]*input;
                    karplus_strong_counters[uni][OSC1]++;
                }
                else {
                    TJBox_Float32 ks_sample = 0.5f*karplus_strong_buffers[uni][OSC1]->delayed(delay-1.5f) + 0.5f*karplus_strong_buffers[uni][OSC1]->delayed(delay-0.5f);
                    TJBox_Float32 a = expf(1.1f*osc_mod3_amount_with_cv_with_mod_filtered[OSC1]*-2*PI/frequencies_filtered[uni][OSC1]/INTERNAL_SAMPLE_RATE);
                    karplus_strong_buffers[uni][OSC1]->pushSample(a*ks_sample);
                    karplus_strong_buffers[uni][OSC1]->popSample();
                    ks_output[0] += spread_left_mult[uni][OSC1]*ks_sample;
                    ks_output[1] += spread_right_mult[uni][OSC1]*ks_sample;
                }
            }
            output[0][OSC1] = ks_output[0];
            output[1][OSC1] = ks_output[1];
        }
        
        // OSC 2 Karplus-Strong
        if (properties->osc2_mod3_select == OSC2_MOD3_SELECT_PLUCK) {
            TJBox_Float32 ks_output[2];
            ks_output[0] = 0.0;
            ks_output[1] = 0.0;
            
            if (new_note) {
                for (int uni = 0; uni < OSC2_UNISON_DENSITY_MAX; uni++) {
                    karplus_strong_counters[uni][OSC2] = 0;
                    karplus_strong_buffers[uni][OSC2]->clear();
                }
            }
            for (int uni = 0; uni < properties->osc2_unison_density_value; uni++) {
                TJBox_Float32 delay = 1.0f/frequencies[uni][OSC2];
                if (karplus_strong_counters[uni][OSC2] <= delay+1) {
                    TJBox_Float32 input = (1.0f - osc2_noise_filtered_with_mod)*raw_output[uni][OSC2] + osc2_noise_filtered_with_mod*1.5f*raw_noise[uni][OSC2];
                    karplus_strong_buffers[uni][OSC2]->pushSample(input);
                    karplus_strong_buffers[uni][OSC2]->popSample();
                    ks_output[0] += spread_left_mult[uni][OSC2]*input;
                    ks_output[1] += spread_right_mult[uni][OSC2]*input;
                    karplus_strong_counters[uni][OSC2]++;
                }
                else {
                    TJBox_Float32 ks_sample = 0.5f*karplus_strong_buffers[uni][OSC2]->delayed(delay-1.5f) + 0.5f*karplus_strong_buffers[uni][OSC2]->delayed(delay-0.5f);
                    TJBox_Float32 a = expf(1.1f*osc_mod3_amount_with_cv_with_mod_filtered[OSC2]*-2*PI/frequencies_filtered[uni][OSC2]/INTERNAL_SAMPLE_RATE);
                    karplus_strong_buffers[uni][OSC2]->pushSample(a*ks_sample);
                    karplus_strong_buffers[uni][OSC2]->popSample();
                    ks_output[0] += spread_left_mult[uni][OSC2]*ks_sample;
                    ks_output[1] += spread_right_mult[uni][OSC2]*ks_sample;
                }
            }
            output[0][OSC2] = ks_output[0];
            output[1][OSC2] = ks_output[1];
        }
        
        // OSC 3 Karplus-Strong
        if (properties->osc3_mod3_select == OSC3_MOD3_SELECT_PLUCK) {
            TJBox_Float32 ks_output[2];
            ks_output[0] = 0.0;
            ks_output[1] = 0.0;
            
            if (new_note) {
                for (int uni = 0; uni < OSC3_UNISON_DENSITY_MAX; uni++) {
                    karplus_strong_counters[uni][OSC3] = 0;
                    karplus_strong_buffers[uni][OSC3]->clear();
                }
            }
            for (int uni = 0; uni < properties->osc3_unison_density_value; uni++) {
                TJBox_Float32 delay = 1.0f/frequencies[uni][OSC3];
                if (karplus_strong_counters[uni][OSC3] <= delay+1) {
                    TJBox_Float32 input = (1.0f - osc3_noise_filtered_with_mod)*raw_output[uni][OSC3] + osc3_noise_filtered_with_mod*1.5f*raw_noise[uni][OSC3];
                    karplus_strong_buffers[uni][OSC3]->pushSample(input);
                    karplus_strong_buffers[uni][OSC3]->popSample();
                    ks_output[0] += spread_left_mult[uni][OSC3]*input;
                    ks_output[1] += spread_right_mult[uni][OSC3]*input;
                    karplus_strong_counters[uni][OSC3]++;
                }
                else {
                    TJBox_Float32 ks_sample = 0.5f*karplus_strong_buffers[uni][OSC3]->delayed(delay-1.5f) + 0.5f*karplus_strong_buffers[uni][OSC3]->delayed(delay-0.5f);
                    TJBox_Float32 a = expf(1.1f*osc_mod3_amount_with_cv_with_mod_filtered[OSC3]*-2*PI/frequencies_filtered[uni][OSC3]/INTERNAL_SAMPLE_RATE);
                    karplus_strong_buffers[uni][OSC3]->pushSample(a*ks_sample);
                    karplus_strong_buffers[uni][OSC3]->popSample();
                    ks_output[0] += spread_left_mult[uni][OSC3]*ks_sample;
                    ks_output[1] += spread_right_mult[uni][OSC3]*ks_sample;
                }
            }
            output[0][OSC3] = ks_output[0];
            output[1][OSC3] = ks_output[1];
        }
        
        // OSC 4 Karplus-Strong
        if (properties->osc4_mod3_select == OSC4_MOD3_SELECT_PLUCK) {
            TJBox_Float32 ks_output[2];
            ks_output[0] = 0.0;
            ks_output[1] = 0.0;
            
            if (new_note) {
                for (int uni = 0; uni < OSC4_UNISON_DENSITY_MAX; uni++) {
                    karplus_strong_counters[uni][OSC4] = 0;
                    karplus_strong_buffers[uni][OSC4]->clear();
                }
            }
            for (int uni = 0; uni < properties->osc4_unison_density_value; uni++) {
                TJBox_Float32 delay = 1.0f/frequencies[uni][OSC4];
                if (karplus_strong_counters[uni][OSC4] <= delay+1) {
                    TJBox_Float32 input = (1.0f - osc4_noise_filtered_with_mod)*raw_output[uni][OSC4] + osc4_noise_filtered_with_mod*1.5f*raw_noise[uni][OSC4];
                    karplus_strong_buffers[uni][OSC4]->pushSample(input);
                    karplus_strong_buffers[uni][OSC4]->popSample();
                    ks_output[0] += spread_left_mult[uni][OSC4]*input;
                    ks_output[1] += spread_right_mult[uni][OSC4]*input;
                    karplus_strong_counters[uni][OSC4]++;
                }
                else {
                    TJBox_Float32 ks_sample = 0.5f*karplus_strong_buffers[uni][OSC4]->delayed(delay-1.5f) + 0.5f*karplus_strong_buffers[uni][OSC4]->delayed(delay-0.5f);
                    TJBox_Float32 a = expf(1.1f*osc_mod3_amount_with_cv_with_mod_filtered[OSC4]*-2*PI/frequencies_filtered[uni][OSC4]/INTERNAL_SAMPLE_RATE);
                    karplus_strong_buffers[uni][OSC4]->pushSample(a*ks_sample);
                    karplus_strong_buffers[uni][OSC4]->popSample();
                    ks_output[0] += spread_left_mult[uni][OSC4]*ks_sample;
                    ks_output[1] += spread_right_mult[uni][OSC4]*ks_sample;
                }
            }
            output[0][OSC4] = ks_output[0];
            output[1][OSC4] = ks_output[1];
        }
        */
        
        // Pan
        // OSC 1
        TJBox_Float32 osc1_pan_filtered = clip(properties->osc1_pan_filtered + 0.5f*osc1_pan_mod);
        if (osc1_pan_filtered > 0.5f) {
            output[1][OSC1] += (2.0f*osc1_pan_filtered - 1.0f)*output[0][OSC1];
            output[0][OSC1] *= 2.0f*(1.0f - 1.0f*osc1_pan_filtered);
        }
        else {
            output[0][OSC1] += (1.0f - 2.0f*osc1_pan_filtered)*output[1][OSC1];
            output[1][OSC1] *= 2.0f*osc1_pan_filtered;
        }
        // OSC 2
        TJBox_Float32 osc2_pan_filtered = clip(properties->osc2_pan_filtered + 0.5f*osc2_pan_mod);
        if (osc2_pan_filtered > 0.5f) {
            output[1][OSC2] += (2.0f*osc2_pan_filtered - 1.0f)*output[0][OSC2];
            output[0][OSC2] *= 2.0f*(1.0f - 1.0f*osc2_pan_filtered);
        }
        else {
            output[0][OSC2] += (1.0f - 2.0f*osc2_pan_filtered)*output[1][OSC2];
            output[1][OSC2] *= 2.0f*osc2_pan_filtered;
        }
        // OSC 3
        TJBox_Float32 osc3_pan_filtered = clip(properties->osc3_pan_filtered + 0.5f*osc3_pan_mod);
        if (osc3_pan_filtered > 0.5f) {
            output[1][OSC3] += (2.0f*osc3_pan_filtered - 1.0f)*output[0][OSC3];
            output[0][OSC3] *= 2.0f*(1.0f - 1.0f*osc3_pan_filtered);
        }
        else {
            output[0][OSC3] += (1.0f - 2.0f*osc3_pan_filtered)*output[1][OSC3];
            output[1][OSC3] *= 2.0f*osc3_pan_filtered;
        }
        // OSC 4
        TJBox_Float32 osc4_pan_filtered = clip(properties->osc4_pan_filtered + 0.5f*osc4_pan_mod);
        if (osc4_pan_filtered > 0.5f) {
            output[1][OSC4] += (2.0f*osc4_pan_filtered - 1.0f)*output[0][OSC4];
            output[0][OSC4] *= 2.0f*(1.0f - 1.0f*osc4_pan_filtered);
        }
        else {
            output[0][OSC4] += (1.0f - 2.0f*osc4_pan_filtered)*output[1][OSC4];
            output[1][OSC4] *= 2.0f*osc4_pan_filtered;
        }
        
        mix_vec_filtered = iir_old_vec*mix_vec_filtered + iir_new_vec*mix_vec;
        output[0] = output[0]*mix_vec;
        output[1] = output[1]*mix_vec;
        
		if (outputs) {
		}
        
        new_note = false;
        force_update = false;
    }
    
    void calc_linear_fm_used(void) {
        linear_fm_used = false;
        
        linear_fm_used |= properties->osc1_mod3_select == OSC1_MOD3_SELECT_FM_1;
        linear_fm_used |= properties->osc1_mod3_select == OSC1_MOD3_SELECT_FM_2;
        linear_fm_used |= properties->osc1_mod3_select == OSC1_MOD3_SELECT_FM_3;
        linear_fm_used |= properties->osc1_mod3_select == OSC1_MOD3_SELECT_FM_4;
        
        linear_fm_used |= properties->osc2_mod3_select == OSC2_MOD3_SELECT_FM_1;
        linear_fm_used |= properties->osc2_mod3_select == OSC2_MOD3_SELECT_FM_2;
        linear_fm_used |= properties->osc2_mod3_select == OSC2_MOD3_SELECT_FM_3;
        linear_fm_used |= properties->osc2_mod3_select == OSC2_MOD3_SELECT_FM_4;
        
        linear_fm_used |= properties->osc3_mod3_select == OSC3_MOD3_SELECT_FM_1;
        linear_fm_used |= properties->osc3_mod3_select == OSC3_MOD3_SELECT_FM_2;
        linear_fm_used |= properties->osc3_mod3_select == OSC3_MOD3_SELECT_FM_3;
        linear_fm_used |= properties->osc3_mod3_select == OSC3_MOD3_SELECT_FM_4;
        
        linear_fm_used |= properties->osc4_mod3_select == OSC4_MOD3_SELECT_FM_1;
        linear_fm_used |= properties->osc4_mod3_select == OSC4_MOD3_SELECT_FM_2;
        linear_fm_used |= properties->osc4_mod3_select == OSC4_MOD3_SELECT_FM_3;
        linear_fm_used |= properties->osc4_mod3_select == OSC4_MOD3_SELECT_FM_4;
    }
    
    void calc_rm_used(void) {
        rm_used = false;
        
        rm_used |= properties->osc1_mod3_select == OSC1_MOD3_SELECT_RM_1;
        rm_used |= properties->osc1_mod3_select == OSC1_MOD3_SELECT_RM_2;
        rm_used |= properties->osc1_mod3_select == OSC1_MOD3_SELECT_RM_3;
        rm_used |= properties->osc1_mod3_select == OSC1_MOD3_SELECT_RM_4;
        
        rm_used |= properties->osc2_mod3_select == OSC2_MOD3_SELECT_RM_1;
        rm_used |= properties->osc2_mod3_select == OSC2_MOD3_SELECT_RM_2;
        rm_used |= properties->osc2_mod3_select == OSC2_MOD3_SELECT_RM_3;
        rm_used |= properties->osc2_mod3_select == OSC2_MOD3_SELECT_RM_4;
        
        rm_used |= properties->osc3_mod3_select == OSC3_MOD3_SELECT_RM_1;
        rm_used |= properties->osc3_mod3_select == OSC3_MOD3_SELECT_RM_2;
        rm_used |= properties->osc3_mod3_select == OSC3_MOD3_SELECT_RM_3;
        rm_used |= properties->osc3_mod3_select == OSC3_MOD3_SELECT_RM_4;
        
        rm_used |= properties->osc4_mod3_select == OSC4_MOD3_SELECT_RM_1;
        rm_used |= properties->osc4_mod3_select == OSC4_MOD3_SELECT_RM_2;
        rm_used |= properties->osc4_mod3_select == OSC4_MOD3_SELECT_RM_3;
        rm_used |= properties->osc4_mod3_select == OSC4_MOD3_SELECT_RM_4;
    }
    
    void calc_pluck_used(void) {
        pluck_used = false;
        
        pluck_used |= properties->osc1_mod3_select == OSC1_MOD3_SELECT_PLUCK;
        pluck_used |= properties->osc2_mod3_select == OSC2_MOD3_SELECT_PLUCK;
        pluck_used |= properties->osc3_mod3_select == OSC3_MOD3_SELECT_PLUCK;
        pluck_used |= properties->osc4_mod3_select == OSC4_MOD3_SELECT_PLUCK;
    }
};
