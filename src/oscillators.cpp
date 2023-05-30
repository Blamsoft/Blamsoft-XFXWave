#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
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

oscillators_t::oscillators_t(data_t const *const properties_init, wavetables_t *wavetables_init, int voice_init) :
    wavetables(wavetables_init), properties(properties_init), voice(voice_init) {
    cross_fade_counter = OSC_UPDATE_DIVIDER;
    my_rand = new my_rand_t();
    for (int uni = 0; uni < OSC1_UNISON_DENSITY_MAX; uni++) {
        midi_num_offsets[uni] = zeros;
        frequencies[uni] = zeros;
        frequencies_filtered[uni] = zeros;
        masks[uni] = zeros;
        spread_left_mult[uni] = zeros;
        spread_right_mult[uni] = zeros;
        //karplus_strong_buffers[uni][OSC1] = new circular_buffer_mono_t(false);
        //karplus_strong_buffers[uni][OSC2] = new circular_buffer_mono_t(false);
        //karplus_strong_buffers[uni][OSC3] = new circular_buffer_mono_t(false);
        //karplus_strong_buffers[uni][OSC4] = new circular_buffer_mono_t(false);
        //karplus_strong_counters[uni][OSC1] = 0;
        //karplus_strong_counters[uni][OSC2] = 0;
        //karplus_strong_counters[uni][OSC3] = 0;
        //karplus_strong_counters[uni][OSC4] = 0;
    }
    mix_vec = zeros;
    mix_vec_filtered = zeros;
    force_update = false;
    // previous
    osc1_midi_num_with_mod_prev = -1;
    osc2_midi_num_with_mod_prev = -1;
    osc3_midi_num_with_mod_prev = -1;
    osc4_midi_num_with_mod_prev = -1;
    osc1_unison_detune_prev = -1.0f;
    osc2_unison_detune_prev = -1.0f;
    osc3_unison_detune_prev = -1.0f;
    osc4_unison_detune_prev = -1.0f;
    osc1_unison_density_value_prev = -1;
    osc2_unison_density_value_prev = -1;
    osc3_unison_density_value_prev = -1;
    osc4_unison_density_value_prev = -1;
    osc1_unison_spread_filtered_prev = -1.0f;
    osc2_unison_spread_filtered_prev = -1.0f;
    osc3_unison_spread_filtered_prev = -1.0f;
    osc4_unison_spread_filtered_prev = -1.0f;
    osc1_unison_blend_filtered_prev = 0.0;
    osc2_unison_blend_filtered_prev = 0.0;
    osc3_unison_blend_filtered_prev = 0.0;
    osc4_unison_blend_filtered_prev = 0.0;
    osc1_octave_value_prev = 99;
    osc2_octave_value_prev = 99;
    osc3_octave_value_prev = 99;
    osc4_octave_value_prev = 99;
    osc1_semi_value_prev = 99;
    osc2_semi_value_prev = 99;
    osc3_semi_value_prev = 99;
    osc4_semi_value_prev = 99;
    osc1_fine_value_prev = -1.0f;
    osc2_fine_value_prev = -1.0f;
    osc3_fine_value_prev = -1.0f;
    osc4_fine_value_prev = -1.0f;
    osc1_unison_tuning_prev = -1;
    osc2_unison_tuning_prev = -1;
    osc3_unison_tuning_prev = -1;
    osc4_unison_tuning_prev = -1;
    master_tune_value_prev = -1.0f;
    system_sample_rate_prev = -1;
        
    noise = new noise_t();
    fm_in_samples = new circular_buffer_t();
    fm_up_samples = new circular_buffer_t();
    rm_in_samples = new circular_buffer_t();
    rm_up_samples = new circular_buffer_t();
    calc_samples[0] = new circular_buffer_t();
    calc_samples[1] = new circular_buffer_t();
    out_samples[0] = new circular_buffer_t();
    out_samples[1] = new circular_buffer_t();
    oversampler = new oversample_t();
    oversample_factor = 1;
    oversample_factor_prev = -1;
    linear_fm_used = false;
    rm_used = false;
    pluck_used = false;
    output_for_fm_rm = zeros;
    osc_mod3_amount_with_cv_with_mod_filtered = zeros;
}

oscillators_t::~oscillators_t() {
    delete my_rand;
    delete oversampler;
    delete calc_samples[0];
    delete calc_samples[1];
    delete out_samples[0];
    delete out_samples[1];
}
