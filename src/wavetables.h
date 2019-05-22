//#include "logger.hpp"
//using namespace rack;
#define INTERNAL_SAMPLE_RATE properties->system_sample_rate
#define NUM_OSCILLATORS 1
#define NUM_VOICES 16
#define MOD_AMT_MAX 2047

#define OSC1 0
#define OSC2 1
#define OSC3 2
#define OSC4 3

#define NUM_CACHED_WAVETABLES 4096
#define NUM_GUI_HARMONICS 26
#define IN_USE 2
#define MIN_TABLE_SIZE 512
#define MAX_TABLE_SIZE 2048
//#define SPECTRUM_SIZE 2048

#define my_floor(a) (((a) < 0) ? ((int)(a) - 1) : ((int)(a)))

// http://code.google.com/p/fastapprox/source/browse/trunk/fastapprox
static inline float fastpow2(float p) {
    float offset = (p < 0) ? 1.0f : 0.0f;
    float clipp = (p < -126) ? -126.0f : p;
    int w = (int)clipp;
    float z = clipp - w + offset;
    union { unsigned int i; float f; } v = { (unsigned int) ( (1 << 23) * (clipp + 121.2740575f + 27.7280233f / (4.84252568f - z) - 1.49012907f * z) ) };
    return v.f;
}

class lag_t {
private:
    TJBox_Float32 a, output, lag_time_prev;
    int system_sample_rate_prev;
public:
    
    lag_t(void) {
        a = 0.999f;
        output = 0.0;
        lag_time_prev = -1.0f;
        system_sample_rate_prev = 0;
    }
    
    inline TJBox_Float32 tick(int system_sample_rate, int divider, TJBox_Float32 lag_time, TJBox_Float32 input) {
        if (lag_time != lag_time_prev || system_sample_rate != system_sample_rate_prev) {
            a = exp(-1.0f*divider/(system_sample_rate*lag_time));
            lag_time_prev = lag_time;
            system_sample_rate_prev = system_sample_rate;
        }
        output = a*output + (1.0f - a)*input;
        return output;
    }
    
    inline TJBox_Float32 tick_a(TJBox_Float32 my_a, TJBox_Float32 input) {
        output = my_a*output + (1.0f - my_a)*input;
        return output;
    }
    
    inline void reset(void) {
        output = 0.0;
    }
};

class wavetables_t {
private:
    // GUI Interface
    class data_t const *const properties;
    // data
    kiss_fftr_cfg fft_cfg_0;
	kiss_fftr_cfg ifft_cfg_0;
	kiss_fftr_cfg fft_cfg_1;
	kiss_fftr_cfg ifft_cfg_1;
	kiss_fftr_cfg fft_cfg_2;
	kiss_fftr_cfg ifft_cfg_2;
    TJBox_Float32 *processed_waveform_pointers[NUM_VOICES][NUM_OSCILLATORS];
    TJBox_Float32 *processed_waveform_pointers_prev[NUM_VOICES][NUM_OSCILLATORS];
    TJBox_Float32 *processed_waveform_cross_fade_buffers[NUM_VOICES][NUM_OSCILLATORS];
    TJBox_Float32 *processed_waveforms[NUM_OSCILLATORS][NUM_CACHED_WAVETABLES];
    kiss_fft_cpx *processed_waveforms_complex[NUM_OSCILLATORS][NUM_CACHED_WAVETABLES];
    int use_counters[NUM_OSCILLATORS][NUM_CACHED_WAVETABLES];
    int processed_waveforms_wavetable_select[NUM_OSCILLATORS][NUM_CACHED_WAVETABLES];
    int processed_waveforms_wavetable_size[NUM_OSCILLATORS][NUM_CACHED_WAVETABLES];
    int processed_waveforms_num_harm[NUM_OSCILLATORS][NUM_CACHED_WAVETABLES];
    int processed_waveforms_position[NUM_OSCILLATORS][NUM_CACHED_WAVETABLES];
    int processed_waveforms_mod1_select[NUM_OSCILLATORS][NUM_CACHED_WAVETABLES];
    int processed_waveforms_mod2_select[NUM_OSCILLATORS][NUM_CACHED_WAVETABLES];
    int processed_waveforms_mod3_select[NUM_OSCILLATORS][NUM_CACHED_WAVETABLES];
    int processed_waveforms_mod1_amt[NUM_OSCILLATORS][NUM_CACHED_WAVETABLES];
    int processed_waveforms_mod2_amt[NUM_OSCILLATORS][NUM_CACHED_WAVETABLES];
    int processed_waveforms_mod3_amt[NUM_OSCILLATORS][NUM_CACHED_WAVETABLES];
    int processed_waveforms_eq_offset[NUM_OSCILLATORS][NUM_CACHED_WAVETABLES];
    int processed_waveforms_eq_depth[NUM_OSCILLATORS][NUM_CACHED_WAVETABLES];
    int processed_waveforms_mod_post[NUM_OSCILLATORS][NUM_CACHED_WAVETABLES];
    TJBox_Float32 processed_waveforms_magnitude[NUM_OSCILLATORS][NUM_CACHED_WAVETABLES];
    TJBox_Float32 processed_waveforms_phase[NUM_OSCILLATORS][NUM_CACHED_WAVETABLES];
    //TJBox_Float32 processed_waveforms_spectrum[NUM_OSCILLATORS][NUM_CACHED_WAVETABLES];
    kiss_fft_cpx *current_processed_waveform_complex[NUM_VOICES][NUM_OSCILLATORS];
    int current_processed_waveform_position[NUM_VOICES][NUM_OSCILLATORS];
    int current_processed_waveform_mod1_amt[NUM_VOICES][NUM_OSCILLATORS];
    int current_processed_waveform_mod2_amt[NUM_VOICES][NUM_OSCILLATORS];
    int current_processed_waveform_mod3_amt[NUM_VOICES][NUM_OSCILLATORS];
    int current_processed_waveform_eq_offset[NUM_VOICES][NUM_OSCILLATORS];
    int current_processed_waveform_eq_depth[NUM_VOICES][NUM_OSCILLATORS];
    int current_processed_waveform_wavetable_select[NUM_VOICES][NUM_OSCILLATORS];
    int current_processed_waveform_wavetable_size[NUM_VOICES][NUM_OSCILLATORS];
    int current_processed_waveform_mod1_select[NUM_VOICES][NUM_OSCILLATORS];
    int current_processed_waveform_mod2_select[NUM_VOICES][NUM_OSCILLATORS];
    int current_processed_waveform_mod3_select[NUM_VOICES][NUM_OSCILLATORS];
    int current_processed_waveform_mod_post[NUM_VOICES][NUM_OSCILLATORS];
    TJBox_Float32 current_processed_waveform_magnitude[NUM_VOICES][NUM_OSCILLATORS];
    TJBox_Float32 current_processed_waveform_phase[NUM_VOICES][NUM_OSCILLATORS];
    //TJBox_Float32 current_processed_waveform_spectrum[NUM_VOICES][NUM_OSCILLATORS];
    int4x32 next_cache_loc;
    int4x32 last_cache_loc[NUM_VOICES];
    TJBox_Float32 magnitudes_total[NUM_OSCILLATORS];
    TJBox_Float32 magnitudes_hash[NUM_OSCILLATORS];
    TJBox_Float32 phases_hash[NUM_OSCILLATORS];
    TJBox_Float32 magnitudes[NUM_OSCILLATORS][NUM_GUI_HARMONICS];
    TJBox_Float32 phases[NUM_OSCILLATORS][NUM_GUI_HARMONICS];
    //TJBox_Float32 spectrum[NUM_OSCILLATORS][SPECTRUM_SIZE];
    int mod_post_hash[NUM_OSCILLATORS];
    lag_t *lag;
    float4x32 iir_new_vec;
    float4x32 iir_old_vec;
    TJBox_Float32 fm_sin_table[MAX_TABLE_SIZE];
    //envelope_t *spectrum_env[NUM_OSCILLATORS];
    // functions
    TJBox_Float32 raw_waveform_interp(int osc, int pos, TJBox_Float32 index);
    TJBox_Float32 processed_waveform_interp(int voice, int osc, TJBox_Float32 index);
public:
    TJBox_Float32 *current_processed_waveform[NUM_VOICES][NUM_OSCILLATORS];
    //TJBox_Float32 spectrum_hash[NUM_OSCILLATORS];
    TJBox_Float32 *raw_waveforms[NUM_OSCILLATORS];
    void display_raw_waveform(int osc, int pos);
    void display_current_processed_waveform(int voice, int osc);
    int wavetable_select[NUM_OSCILLATORS];
    bool reload[NUM_OSCILLATORS];
    
    wavetables_t(data_t const *const properties_init) : properties(properties_init) {
        fft_cfg_0 = kiss_fftr_alloc(MIN_TABLE_SIZE<<0, false, 0, 0);
		ifft_cfg_0 = kiss_fftr_alloc(MIN_TABLE_SIZE<<0, true, 0, 0);
		fft_cfg_1 = kiss_fftr_alloc(MIN_TABLE_SIZE<<1, false, 0, 0);
		ifft_cfg_1 = kiss_fftr_alloc(MIN_TABLE_SIZE<<1, true, 0, 0);
		fft_cfg_2 = kiss_fftr_alloc(MIN_TABLE_SIZE<<2, false, 0, 0);
		ifft_cfg_2 = kiss_fftr_alloc(MIN_TABLE_SIZE<<2, true, 0, 0);
        for (int osc = 0; osc < NUM_OSCILLATORS; osc++) {
            next_cache_loc[osc] = 0;
            raw_waveforms[osc] = NULL;
            for (int voice = 0; voice < NUM_VOICES; voice++) {
                current_processed_waveform[voice][osc] = new TJBox_Float32[MAX_TABLE_SIZE];
                memset(current_processed_waveform[voice][osc], 0, MAX_TABLE_SIZE*sizeof(TJBox_Float32));
                current_processed_waveform_complex[voice][osc] = new kiss_fft_cpx[MAX_TABLE_SIZE/2+1];
				for (int k = 0; k < MAX_TABLE_SIZE / 2 + 1; k++) {
					current_processed_waveform_complex[voice][osc][k].r = 0.0;
					current_processed_waveform_complex[voice][osc][k].i = 0.0;
				}
                current_processed_waveform_position[voice][osc] = -1;
                current_processed_waveform_mod1_amt[voice][osc] = -1;
                current_processed_waveform_mod2_amt[voice][osc] = -1;
                current_processed_waveform_mod3_amt[voice][osc] = -1;
                current_processed_waveform_eq_offset[voice][osc] = -1;
                current_processed_waveform_eq_depth[voice][osc] = -1;
                current_processed_waveform_wavetable_select[voice][osc] = -1;
                current_processed_waveform_wavetable_size[voice][osc] = -1;
                current_processed_waveform_mod1_select[voice][osc] = -1;
                current_processed_waveform_mod2_select[voice][osc] = -1;
                current_processed_waveform_mod3_select[voice][osc] = -1;
                current_processed_waveform_mod_post[voice][osc] = -1;
                current_processed_waveform_magnitude[voice][osc] = -1.0f;
                current_processed_waveform_phase[voice][osc] = -1.0f;
                //current_processed_waveform_spectrum[voice][osc] = -1.0f;
                reload[osc] = false;
            }
            for (int j = 0; j < NUM_CACHED_WAVETABLES; j++) {
                use_counters[osc][j] = 0;
                processed_waveforms[osc][j] = new TJBox_Float32[MAX_TABLE_SIZE+1];
                memset(processed_waveforms[osc][j], 0, (MAX_TABLE_SIZE+1)*sizeof(TJBox_Float32));
                processed_waveforms_complex[osc][j] = new kiss_fft_cpx[MAX_TABLE_SIZE/2+1];
				for (int k = 0; k < MAX_TABLE_SIZE / 2 + 1; k++) {
					processed_waveforms_complex[osc][j][k].r = 0.0;
					processed_waveforms_complex[osc][j][k].i = 0.0;
				}
                processed_waveforms_wavetable_select[osc][j] = -1;
                processed_waveforms_wavetable_size[osc][j] = -1;
                processed_waveforms_num_harm[osc][j] = -1;
                processed_waveforms_mod1_select[osc][j] = -1;
                processed_waveforms_mod2_select[osc][j] = -1;
                processed_waveforms_mod3_select[osc][j] = -1;
                processed_waveforms_mod_post[osc][j] = -1;
                processed_waveforms_magnitude[osc][j] = -1.0f;
                processed_waveforms_phase[osc][j] = -1.0f;
                //processed_waveforms_spectrum[osc][j] = -1.0f;
                processed_waveforms_position[osc][j] = -1;
                processed_waveforms_mod1_amt[osc][j] = -1;
                processed_waveforms_mod2_amt[osc][j] = -1;
                processed_waveforms_mod3_amt[osc][j] = -1;
                processed_waveforms_eq_offset[osc][j] = -1;
                processed_waveforms_eq_depth[osc][j] = -1;
            }
            for (int voice = 0; voice < NUM_VOICES; voice++) {
                processed_waveform_cross_fade_buffers[voice][osc] = new TJBox_Float32[MAX_TABLE_SIZE+1];
                memset(processed_waveform_cross_fade_buffers[voice][osc], 0, (MAX_TABLE_SIZE+1)*sizeof(TJBox_Float32));
                processed_waveform_pointers[voice][osc] = processed_waveform_cross_fade_buffers[voice][osc];
                processed_waveform_pointers_prev[voice][osc] = processed_waveform_cross_fade_buffers[voice][osc];
                last_cache_loc[voice][osc] = 0;
            }
            magnitudes_total[osc] = 0.0;
            magnitudes_hash[osc] = 0.0;
            phases_hash[osc] = 0.0;
            for (int i = 0; i < NUM_GUI_HARMONICS; i++) {
                magnitudes[osc][i] = 0.0;
                phases[osc][i] = 0.0;
            }
            mod_post_hash[osc] = -1;
            wavetable_select[osc] = -1;
            //spectrum_env[osc] = new envelope_t(properties, routing, ID_AMP2+1+osc);
            //spectrum_hash[osc] = 0.0;
        }
        TJBox_Float32 iir_new = 0.2f;
        float4x32 iir_new_vec_tmp = {iir_new, iir_new, iir_new, iir_new};
        iir_new_vec = iir_new_vec_tmp;
        iir_old_vec = ones - iir_new_vec;
        for (int i = 0; i < MAX_TABLE_SIZE; i++) {
            fm_sin_table[i] = sin_lookup((TJBox_Float32)i/MAX_TABLE_SIZE);
        }
        lag = new lag_t;
    }

    ~wavetables_t() {
		free(fft_cfg_0);
		free(ifft_cfg_0);
		free(fft_cfg_1);
		free(ifft_cfg_1);
		free(fft_cfg_2);
		free(ifft_cfg_2);
        for (int osc = 0; osc < NUM_OSCILLATORS; osc++) {
            for (int voice = 0; voice < NUM_VOICES; voice++) {
                delete[] current_processed_waveform[voice][osc];
                delete[] current_processed_waveform_complex[voice][osc];
            }
            for (int j = 0; j < NUM_CACHED_WAVETABLES; j++) {
                delete[] processed_waveforms[osc][j];
                delete[] processed_waveforms_complex[osc][j];
            }
            for (int voice = 0; voice < NUM_VOICES; voice++) {
                delete[] processed_waveform_cross_fade_buffers[voice][osc];
            }
        }
    }
    
    inline void decrement_use_counters(void) {
        for (int osc = 0; osc < NUM_OSCILLATORS; osc++) {
            for (int j = 0; j < NUM_CACHED_WAVETABLES; j++) {
                if (use_counters[osc][j] > 0) {
                    use_counters[osc][j]--;
                }
            }
        }
    }
    
    inline TJBox_Float32 *lookup_processed_waveform(bool *miss, TJBox_Float32 *cross_fade_buffer, int voice, int osc, int num_harm, TJBox_Float32 frequency, int position, int mod1_select, int mod2_select, int mod3_select, int mod1_amt, int mod2_amt, int mod3_amt, int eq_offset, int eq_depth) {
        // Look in cache
        int cache_loc = last_cache_loc[voice][osc];
        for (int i = 0; i < NUM_CACHED_WAVETABLES; i++) {
            if (processed_waveforms_num_harm[osc][cache_loc] == num_harm &&
                processed_waveforms_position[osc][cache_loc] == position &&
                processed_waveforms_mod1_amt[osc][cache_loc] == mod1_amt &&
                processed_waveforms_mod2_amt[osc][cache_loc] == mod2_amt &&
                processed_waveforms_mod3_amt[osc][cache_loc] == mod3_amt &&
                processed_waveforms_mod1_select[osc][cache_loc] == mod1_select &&
                processed_waveforms_mod2_select[osc][cache_loc] == mod2_select &&
                processed_waveforms_mod3_select[osc][cache_loc] == mod3_select &&
                processed_waveforms_mod_post[osc][cache_loc] == mod_post_hash[osc] &&
                processed_waveforms_magnitude[osc][cache_loc] == magnitudes_hash[osc] &&
                processed_waveforms_phase[osc][cache_loc] == phases_hash[osc] &&
                //processed_waveforms_spectrum[osc][cache_loc] == spectrum_hash[osc] &&
                processed_waveforms_eq_offset[osc][cache_loc] == eq_offset &&
                processed_waveforms_eq_depth[osc][cache_loc] == eq_depth &&
                processed_waveforms_wavetable_select[osc][cache_loc] == wavetable_select[osc] &&
                processed_waveforms_wavetable_size[osc][cache_loc] == properties->table_size) {
                use_counters[osc][cache_loc] = IN_USE;
                last_cache_loc[voice][osc] = cache_loc;
                return processed_waveforms[osc][cache_loc];
            }
            cache_loc--;
            if (cache_loc < 0) {
                cache_loc += NUM_CACHED_WAVETABLES;
            }
        }
        // Miss
        *miss = true;
        cache_loc = last_cache_loc[voice][osc];
        for (int i = 0; i < (MIN_TABLE_SIZE<<properties->table_size)+1; i++) {
            cross_fade_buffer[i] = processed_waveforms[osc][cache_loc][i];
        }
        // Kick one out
        cache_loc = next_cache_loc[osc];
        while (use_counters[osc][cache_loc] > 0) {
            cache_loc++;
            cache_loc %= NUM_CACHED_WAVETABLES;
            if (cache_loc == 0) {
                break;
            }
        }
        // Set up next time
        next_cache_loc[osc] = cache_loc + 1;
        next_cache_loc[osc] %= NUM_CACHED_WAVETABLES;
        // If current processed waveform has changed, need a new fft
        if (current_processed_waveform_position[voice][osc] != position ||
            current_processed_waveform_mod1_amt[voice][osc] != mod1_amt ||
            current_processed_waveform_mod2_amt[voice][osc] != mod2_amt ||
            current_processed_waveform_mod3_amt[voice][osc] != mod3_amt ||
            current_processed_waveform_mod1_select[voice][osc] != mod1_select ||
            current_processed_waveform_mod2_select[voice][osc] != mod2_select ||
            current_processed_waveform_mod3_select[voice][osc] != mod3_select ||
            current_processed_waveform_mod_post[voice][osc] != mod_post_hash[osc] ||
            current_processed_waveform_magnitude[voice][osc] != magnitudes_hash[osc] ||
            current_processed_waveform_phase[voice][osc] != phases_hash[osc] ||
            //current_processed_waveform_spectrum[voice][osc] != spectrum_hash[osc] ||
            current_processed_waveform_eq_offset[voice][osc] != eq_offset ||
            current_processed_waveform_eq_depth[voice][osc] != eq_depth ||
            current_processed_waveform_wavetable_select[voice][osc] != wavetable_select[osc] ||
            current_processed_waveform_wavetable_size[voice][osc] != properties->table_size) {
            
            // Look for another voice's waveform
            int waveform_voice = -1;
            for (int v = 0; v < NUM_VOICES; v++) {
                if (v == voice) {
                    continue;
                }
                if (current_processed_waveform_position[v][osc] == position &&
                    current_processed_waveform_mod1_amt[v][osc] == mod1_amt &&
                    current_processed_waveform_mod1_select[v][osc] == mod1_select &&
                    current_processed_waveform_wavetable_select[v][osc] == wavetable_select[osc] &&
                    current_processed_waveform_wavetable_size[v][osc] == properties->table_size) {
                    
                    waveform_voice = v;
                    break;
                }
            }
            if (waveform_voice < 0) {
				update_current_processed_waveform(voice, osc, position, mod1_select, mod2_select, mod3_select, mod1_amt, mod2_amt, mod3_amt);
				// JBox_FFTRealForward(9+properties->table_size, current_processed_waveform[voice][osc]);
				if (properties->table_size == 0) {
					kiss_fftr(fft_cfg_0, current_processed_waveform[voice][osc], current_processed_waveform_complex[voice][osc]);
				}
				else if (properties->table_size == 1) {
					kiss_fftr(fft_cfg_1, current_processed_waveform[voice][osc], current_processed_waveform_complex[voice][osc]);
				}
				else if (properties->table_size == 2) {
					kiss_fftr(fft_cfg_2, current_processed_waveform[voice][osc], current_processed_waveform_complex[voice][osc]);
				}
                // Remove DC
                current_processed_waveform_complex[voice][osc][0].r = 0.0;
                current_processed_waveform_complex[voice][osc][0].i = 0.0;
            }
            else {
                // use existing waveform
                for (int i = 0; i < MIN_TABLE_SIZE<<properties->table_size; i++) {
                    current_processed_waveform[voice][osc][i] = current_processed_waveform[waveform_voice][osc][i];
                }
            }
            
            //WARN("Forward FFT! voice = %d, wavetable_select = %d, cache_loc = %d, num_harm = %d, position = %d, mod1_amt = %d, mod2_amt = %d, mod3_amt = %d", voice, wavetable_select[osc], cache_loc, num_harm, position, mod1_amt, mod2_amt, mod3_amt);
            current_processed_waveform_position[voice][osc] = position;
            current_processed_waveform_mod1_amt[voice][osc] = mod1_amt;
            current_processed_waveform_mod2_amt[voice][osc] = mod2_amt;
            current_processed_waveform_mod3_amt[voice][osc] = mod3_amt;
            current_processed_waveform_mod1_select[voice][osc] = mod1_select;
            current_processed_waveform_mod2_select[voice][osc] = mod2_select;
            current_processed_waveform_mod3_select[voice][osc] = mod3_select;
            current_processed_waveform_mod_post[voice][osc] = mod_post_hash[osc];
            current_processed_waveform_magnitude[voice][osc] = magnitudes_hash[osc];
            current_processed_waveform_phase[voice][osc] = phases_hash[osc];
            //current_processed_waveform_spectrum[voice][osc] = spectrum_hash[osc];
            current_processed_waveform_eq_offset[voice][osc] = eq_offset;
            current_processed_waveform_eq_depth[voice][osc] = eq_depth;
            current_processed_waveform_wavetable_select[voice][osc] = wavetable_select[osc];
            current_processed_waveform_wavetable_size[voice][osc] = properties->table_size;
        }
        // Anti-aliasing
        int i = 0;
        for (i = 0; i < 1+1*num_harm; i++) {
            processed_waveforms_complex[osc][cache_loc][i].r = current_processed_waveform_complex[voice][osc][i].r;
            processed_waveforms_complex[osc][cache_loc][i].i = current_processed_waveform_complex[voice][osc][i].i;
        }
        for (; i < (MIN_TABLE_SIZE<<properties->table_size)/2; i++) {
			processed_waveforms_complex[osc][cache_loc][i].r = 0.0;
			processed_waveforms_complex[osc][cache_loc][i].i = 0.0;
        }
        // Spectral Filter
        //spectral_filter(processed_waveforms[osc][cache_loc], osc, num_harm, frequency, eq_offset, eq_depth);
        // Convert to time domain
        // JBox_FFTRealInverse(9+properties->table_size, processed_waveforms[osc][cache_loc]);
		if (properties->table_size == 0) {
			kiss_fftri(ifft_cfg_0, processed_waveforms_complex[osc][cache_loc], processed_waveforms[osc][cache_loc]);
		}
		else if (properties->table_size == 1) {
			kiss_fftri(ifft_cfg_1, processed_waveforms_complex[osc][cache_loc], processed_waveforms[osc][cache_loc]);
		}
		else if (properties->table_size == 2) {
			kiss_fftri(ifft_cfg_2, processed_waveforms_complex[osc][cache_loc], processed_waveforms[osc][cache_loc]);
		}
        // Neither the forward nor inverse FFT does any scaling. Here we compensate for that.
        float scale = 1.0f/(MIN_TABLE_SIZE<<properties->table_size);
		for (i = 0; i < MIN_TABLE_SIZE<<properties->table_size; i++) {
			processed_waveforms[osc][cache_loc][i] *= scale;
		}
        processed_waveforms[osc][cache_loc][MIN_TABLE_SIZE<<properties->table_size] = processed_waveforms[osc][cache_loc][0];
        //spectral_filter_normalize(processed_waveforms[osc][cache_loc], osc);
        // Store settings for new waveform
        processed_waveforms_num_harm[osc][cache_loc] = num_harm;
        processed_waveforms_position[osc][cache_loc] = position;
        processed_waveforms_mod1_amt[osc][cache_loc] = mod1_amt;
        processed_waveforms_mod2_amt[osc][cache_loc] = mod2_amt;
        processed_waveforms_mod3_amt[osc][cache_loc] = mod3_amt;
        processed_waveforms_mod1_select[osc][cache_loc] = mod1_select;
        processed_waveforms_mod2_select[osc][cache_loc] = mod2_select;
        processed_waveforms_mod3_select[osc][cache_loc] = mod3_select;
        processed_waveforms_mod_post[osc][cache_loc] = mod_post_hash[osc];
        processed_waveforms_magnitude[osc][cache_loc] = magnitudes_hash[osc];
        processed_waveforms_phase[osc][cache_loc] = phases_hash[osc];
        //processed_waveforms_spectrum[osc][cache_loc] = spectrum_hash[osc];
        processed_waveforms_eq_offset[osc][cache_loc] = eq_offset;
        processed_waveforms_eq_depth[osc][cache_loc] = eq_depth;
        processed_waveforms_wavetable_select[osc][cache_loc] = wavetable_select[osc];
        processed_waveforms_wavetable_size[osc][cache_loc] = properties->table_size;
        // This waveform is the latest
        use_counters[osc][cache_loc] = IN_USE;
        last_cache_loc[voice][osc] = cache_loc;
        //WARN("Cache miss! osc = %d, cache_loc = %d, num_harm = %d, position = %d, mod1_amt = %d, mod2_amt = %d, mod3_amt = %d", osc, cache_loc, num_harm, position, mod1_amt, mod2_amt, mod3_amt);
        return processed_waveforms[osc][cache_loc];
    }
    
    inline bool load_waveforms(int voice, int *densities, float4x32 *frequencies, int *positions, int *mod1_selects, int *mod2_selects, int *mod3_selects, int *mod1_amts, int *mod2_amts, int *mod3_amts, int *eq_offsets, int *eq_depths) {
        bool cross_fade = false;
        for (int osc = 0; osc < NUM_OSCILLATORS; osc++) {
            int max_num_harm = 0;
            int num_harm[OSC1_UNISON_DENSITY_MAX];
            for (int uni = 0; uni < densities[osc]; uni++) {
                num_harm[uni] = 1 + (int)((0.5f - frequencies[uni][osc])/frequencies[uni][osc]);
                if (frequencies[uni][osc] > 0.5f) {
                    num_harm[uni] = 0;
                }
                else if (num_harm[uni] > (MIN_TABLE_SIZE<<properties->table_size)/2-1) {
                    num_harm[uni] = (MIN_TABLE_SIZE<<properties->table_size)/2-1;
                }
                if (num_harm[uni] > max_num_harm) {
                    max_num_harm = num_harm[uni];
                }
                //WriteDebug("osc: %d uni: %d, num harm: %d, max num harm: %d, frequency: %f\n", osc, uni, num_harm[uni], max_num_harm, frequencies[uni][osc]);
            }
            bool miss = false;
            TJBox_Float32 *cross_fade_buffer = processed_waveform_cross_fade_buffers[voice][osc];
            TJBox_Float32 *processed_waveform_buffer = lookup_processed_waveform(&miss, cross_fade_buffer, 0, osc, max_num_harm, frequencies[0][osc], positions[osc], mod1_selects[osc], mod2_selects[osc], mod3_selects[osc], mod1_amts[osc], mod2_amts[osc], mod3_amts[osc], eq_offsets[osc], eq_depths[osc]);
            if (miss) {
                // need to use buffer in case current waveform is replaced
                processed_waveform_pointers_prev[voice][osc] = cross_fade_buffer;
                cross_fade = true;
            }
            else if (processed_waveform_buffer != processed_waveform_pointers[voice][osc]) {
                // cache hit but different waveform
                processed_waveform_pointers_prev[voice][osc] = processed_waveform_pointers[voice][osc];
                cross_fade = true;
            }
            else {
                // same waveform
                processed_waveform_pointers_prev[voice][osc] = processed_waveform_pointers[voice][osc];
            }
            processed_waveform_pointers[voice][osc] = processed_waveform_buffer;
        }
        return cross_fade;
    }
       
    inline void waveforms_tick_no_incr(int voice, float4x32 *output, float4x32 *raw_output, float4x32 *x, float4x32 fm_phase, float4x32 rm_amp, float4x32 *output_for_fm_rm, float4x32 *masks, int max_unison_density, float4x32 *spread_left_mult, float4x32 *spread_right_mult) {
        TJBox_Float32 table_size = (TJBox_Float32)(MIN_TABLE_SIZE<<properties->table_size);
        float4x32 table_size_vec = {table_size, table_size, table_size, table_size};
        const float4x32 ones_float = {1.0f, 1.0f, 1.0f, 1.0f};
        const int4x32 ones_int = {1, 1, 1, 1};
        for (int uni = 0; uni < max_unison_density; uni++) {
            float4x32 x_fm = x[uni] + sixtyfours + fm_phase;
            int4x32 x_fm_int = __builtin_convertvector(x_fm, int4x32);
            x_fm -= __builtin_convertvector(x_fm_int, float4x32);
            float4x32 index = x_fm*table_size_vec;
            int4x32 index_int = __builtin_convertvector(index, int4x32);
            int4x32 index_int_plus_one = index_int + ones_int;
            float4x32 frac = index - __builtin_convertvector(index_int, float4x32);
            float4x32 sample_0 = zeros;
            sample_0[OSC1] = processed_waveform_pointers[voice][OSC1][index_int[OSC1]];
            //sample_0[OSC2] = processed_waveform_pointers[voice][OSC2][index_int[OSC2]];
            //sample_0[OSC3] = processed_waveform_pointers[voice][OSC3][index_int[OSC3]];
            //sample_0[OSC4] = processed_waveform_pointers[voice][OSC4][index_int[OSC4]];
            float4x32 sample_1 = zeros;
            sample_1[OSC1] = processed_waveform_pointers[voice][OSC1][index_int_plus_one[OSC1]];
            //sample_1[OSC2] = processed_waveform_pointers[voice][OSC2][index_int_plus_one[OSC2]];
            //sample_1[OSC3] = processed_waveform_pointers[voice][OSC3][index_int_plus_one[OSC3]];
            //sample_1[OSC4] = processed_waveform_pointers[voice][OSC4][index_int_plus_one[OSC4]];
            float4x32 sample = masks[uni]*((ones_float - frac)*sample_0 + frac*sample_1);
            raw_output[uni] = sample;
            sample *= rm_amp;
            if (uni == 0) {
                *output_for_fm_rm = sample;
            }
            output[0] += spread_left_mult[uni]*sample;
            output[1] += spread_right_mult[uni]*sample;
        }
    }
    
    inline void waveforms_tick(int voice, float4x32 *output, float4x32 *raw_output, float4x32 *x, float4x32 fm_phase, float4x32 rm_amp, float4x32 *output_for_fm_rm, float4x32 *frequencies, float4x32 *frequencies_filtered, float4x32 *masks, int max_unison_density, float4x32 *spread_left_mult, float4x32 *spread_right_mult) {
        TJBox_Float32 table_size = (TJBox_Float32)(MIN_TABLE_SIZE<<properties->table_size);
        float4x32 table_size_vec = {table_size, table_size, table_size, table_size};
        const float4x32 ones_float = {1.0f, 1.0f, 1.0f, 1.0f};
        const int4x32 ones_int = {1, 1, 1, 1};
        for (int uni = 0; uni < max_unison_density; uni++) {
            float4x32 x_fm = x[uni] + sixtyfours + fm_phase;
            int4x32 x_fm_int = __builtin_convertvector(x_fm, int4x32);
            x_fm -= __builtin_convertvector(x_fm_int, float4x32);
            float4x32 index = x_fm*table_size_vec;
            int4x32 index_int = __builtin_convertvector(index, int4x32);
            int4x32 index_int_plus_one = index_int + ones_int;
            float4x32 frac = index - __builtin_convertvector(index_int, float4x32);
            float4x32 sample_0 = zeros;
            sample_0[OSC1] = processed_waveform_pointers[voice][OSC1][index_int[OSC1]];
            //sample_0[OSC2] = processed_waveform_pointers[voice][OSC2][index_int[OSC2]];
            //sample_0[OSC3] = processed_waveform_pointers[voice][OSC3][index_int[OSC3]];
            //sample_0[OSC4] = processed_waveform_pointers[voice][OSC4][index_int[OSC4]];
            float4x32 sample_1 = zeros;
            sample_1[OSC1] = processed_waveform_pointers[voice][OSC1][index_int_plus_one[OSC1]];
            //sample_1[OSC2] = processed_waveform_pointers[voice][OSC2][index_int_plus_one[OSC2]];
            //sample_1[OSC3] = processed_waveform_pointers[voice][OSC3][index_int_plus_one[OSC3]];
            //sample_1[OSC4] = processed_waveform_pointers[voice][OSC4][index_int_plus_one[OSC4]];
            float4x32 sample = masks[uni]*((ones_float - frac)*sample_0 + frac*sample_1);
            raw_output[uni] = sample;
            sample *= rm_amp;
            if (uni == 0) {
                *output_for_fm_rm = sample;
            }
            output[0] += spread_left_mult[uni]*sample;
            output[1] += spread_right_mult[uni]*sample;
            frequencies_filtered[uni] = iir_old_vec*frequencies_filtered[uni] + iir_new_vec*frequencies[uni];
            x[uni] += frequencies_filtered[uni];
            int4x32 x_int = __builtin_convertvector(x[uni], int4x32);
            x[uni] -= __builtin_convertvector(x_int, float4x32);
        }
    }
    
    inline void waveforms_prev_tick(int voice, float4x32 *output, float4x32 *raw_output, float4x32 *x, float4x32 fm_phase, float4x32 rm_amp, float4x32 *output_for_fm_rm, float4x32 *frequencies, float4x32 *frequencies_filtered, float4x32 *masks, int max_unison_density, float4x32 *spread_left_mult, float4x32 *spread_right_mult) {
        TJBox_Float32 table_size = (TJBox_Float32)(MIN_TABLE_SIZE<<properties->table_size);
        float4x32 table_size_vec = {table_size, table_size, table_size, table_size};
        const float4x32 ones_float = {1.0f, 1.0f, 1.0f, 1.0f};
        const int4x32 ones_int = {1, 1, 1, 1};
        for (int uni = 0; uni < max_unison_density; uni++) {
            float4x32 x_fm = x[uni] + sixtyfours + fm_phase;
            int4x32 x_fm_int = __builtin_convertvector(x_fm, int4x32);
            x_fm -= __builtin_convertvector(x_fm_int, float4x32);
            float4x32 index = x_fm*table_size_vec;
            int4x32 index_int = __builtin_convertvector(index, int4x32);
            int4x32 index_int_plus_one = index_int + ones_int;
            float4x32 frac = index - __builtin_convertvector(index_int, float4x32);
            float4x32 sample_0 = zeros;
            sample_0[OSC1] = processed_waveform_pointers_prev[voice][OSC1][index_int[OSC1]];
            //sample_0[OSC2] = processed_waveform_pointers_prev[voice][OSC2][index_int[OSC2]];
            //sample_0[OSC3] = processed_waveform_pointers_prev[voice][OSC3][index_int[OSC3]];
            //sample_0[OSC4] = processed_waveform_pointers_prev[voice][OSC4][index_int[OSC4]];
            float4x32 sample_1 = zeros;
            sample_1[OSC1] = processed_waveform_pointers_prev[voice][OSC1][index_int_plus_one[OSC1]];
            //sample_1[OSC2] = processed_waveform_pointers_prev[voice][OSC2][index_int_plus_one[OSC2]];
            //sample_1[OSC3] = processed_waveform_pointers_prev[voice][OSC3][index_int_plus_one[OSC3]];
            //sample_1[OSC4] = processed_waveform_pointers_prev[voice][OSC4][index_int_plus_one[OSC4]];
            float4x32 sample = masks[uni]*((ones_float - frac)*sample_0 + frac*sample_1);
            raw_output[uni] = sample;
            sample *= rm_amp;
            if (uni == 0) {
                *output_for_fm_rm = sample;
            }
            output[0] += spread_left_mult[uni]*sample;
            output[1] += spread_right_mult[uni]*sample;
            frequencies_filtered[uni] = iir_old_vec*frequencies_filtered[uni] + iir_new_vec*frequencies[uni];
            x[uni] += frequencies_filtered[uni];
            int4x32 x_int = __builtin_convertvector(x[uni], int4x32);
            x[uni] -= __builtin_convertvector(x_int, float4x32);
        }
    }
    
    /*
    inline void load_spectrum(int osc) {
        spectrum_env[osc]->reset();
        spectrum_hash[osc] = 0.0;
        for (int i = 0; i < SPECTRUM_SIZE; i++) {
            spectrum[osc][i] = spectrum_env[osc]->tick(true, 1, 1, 0);
            spectrum_hash[osc] += spectrum[osc][i];
        }
    }
    
    inline void spectral_filter(TJBox_Float32 *waveform_fft, int osc, int num_harm, TJBox_Float32 frequency, int eq_offset, int eq_depth) {
        if (osc == OSC1 && properties->osc1_eq_enable == OSC1_EQ_ENABLE_OFF) {
            return;
        }
        if (osc == OSC2 && properties->osc2_eq_enable == OSC2_EQ_ENABLE_OFF) {
            return;
        }
        if (osc == OSC3 && properties->osc3_eq_enable == OSC3_EQ_ENABLE_OFF) {
            return;
        }
        if (osc == OSC4 && properties->osc4_eq_enable == OSC4_EQ_ENABLE_OFF) {
            return;
        }
        TJBox_Float32 offset_value = (TJBox_Float32)eq_offset/MOD_AMT_MAX;
        offset_value = 2*(offset_value - 0.5f);
        offset_value = OSC1_EQ_OFFSET_MAX*offset_value;
        TJBox_Float32 depth = (TJBox_Float32)eq_depth/MOD_AMT_MAX;
        //TJBox_Float32 max_base_freq = 0.5f*INTERNAL_SAMPLE_RATE/num_harm;
        //TJBox_Float32 min_base_freq = 0.5f*INTERNAL_SAMPLE_RATE/(num_harm+1);
        //TJBox_Float32 base_freq = (max_base_freq + min_base_freq)/2;
        TJBox_Float32 base_freq = frequency*INTERNAL_SAMPLE_RATE;
        // log base 2
        TJBox_Float32 log_spec_min = log10f(20)/0.301029995663981f;
        TJBox_Float32 log_spec_max = log10f(20000)/0.301029995663981f;
        for (int i = 2; i < 2+2*num_harm; i+=2) {
            complex_t complex_value;
            complex_value.a = waveform_fft[i+0];
            complex_value.b = waveform_fft[i+1];
            complex_value.calc_polar();
            TJBox_Float32 freq = base_freq + (i/2 - 1)*base_freq;
            TJBox_Float32 log_freq = log10f(freq)/0.301029995663981f;
            log_freq -= offset_value;
            TJBox_Float32 spectrum_index_float = (SPECTRUM_SIZE-1)*(log_freq - log_spec_min)/(log_spec_max - log_spec_min);
            TJBox_Float32 db;
            if (spectrum_index_float <= 0.0) {
                db = depth*40.0f*spectrum[osc][0];
            }
            else if (spectrum_index_float >= SPECTRUM_SIZE-1) {
                db = depth*40.0f*spectrum[osc][SPECTRUM_SIZE-1];
            }
            else {
                int spectrum_index_int = (int)spectrum_index_float;
                TJBox_Float32 frac = spectrum_index_float - spectrum_index_int;
                db = depth*40.0f*((1.0f - frac)*spectrum[osc][spectrum_index_int] + frac*spectrum[osc][spectrum_index_int+1]);
            }
            TJBox_Float32 gain = powf(10.0f, db/20.0f);
            complex_value.mag *= gain;
            complex_value.calc_cartesian();
            waveform_fft[i+0] = complex_value.a;
            waveform_fft[i+1] = complex_value.b;
        }
    }
    
    inline void spectral_filter_normalize(TJBox_Float32 *waveform, int osc) {
        if (osc == OSC1 && properties->osc1_eq_enable == OSC1_EQ_ENABLE_OFF) {
            return;
        }
        if (osc == OSC2 && properties->osc2_eq_enable == OSC2_EQ_ENABLE_OFF) {
            return;
        }
        if (osc == OSC3 && properties->osc3_eq_enable == OSC3_EQ_ENABLE_OFF) {
            return;
        }
        if (osc == OSC4 && properties->osc4_eq_enable == OSC4_EQ_ENABLE_OFF) {
            return;
        }
        // amplitude limit
        TJBox_Float32 my_abs_max = 0.0;
        for (int j = 0; j < MIN_TABLE_SIZE<<properties->table_size; j++) {
            TJBox_Float32 my_fabs_waveform_j = my_fabs(waveform[j]);
            if (my_fabs_waveform_j > my_abs_max) {
                my_abs_max = my_fabs_waveform_j;
            }
        }
        if (my_abs_max > 1.2) {
            for (int j = 0; j < MIN_TABLE_SIZE<<properties->table_size; j++) {
                waveform[j] = waveform[j]/my_abs_max;
            }
        }
    }
    */
    
    /*
     // low pass filter
     for (i = 0; i < 2+2*num_harm; i+=2) {
        complex_t complex_value;
        complex_value.a = current_processed_waveform_fft[voice][osc][i+0];
        complex_value.b = current_processed_waveform_fft[voice][osc][i+1];
        complex_value.calc_polar();
        if (i > 0) {
            TJBox_Float32 base_freq = 0.5f*INTERNAL_SAMPLE_RATE/num_harm;
            TJBox_Float32 freq = base_freq + (i/2 - 1)*base_freq;
            TJBox_Float32 log_freq = log10f(freq);
            TJBox_Float32 log_fc = log10f(500);
            if (log_freq > log_fc) {
                TJBox_Float32 db = -40.0f*(log_freq - log_fc);
                TJBox_Float32 gain = powf(10.0f, db/20.0f);
                complex_value.mag *= gain;
            }
        }
        complex_value.calc_cartesian();
        processed_waveforms[osc][cache_loc][i+0] = complex_value.a;
        processed_waveforms[osc][cache_loc][i+1] = complex_value.b;
     }
     */
    
    inline void update_current_processed_waveform(int voice, int osc, int position, int mod1, int mod2, int mod3, int mod1_amt, int mod2_amt, int mod3_amt) {
        if (raw_waveforms[osc]) {
            int h = 0;
            for (int i = 0; i < MAX_TABLE_SIZE; i += 4>>properties->table_size) {
                current_processed_waveform[voice][osc][h] = raw_waveforms[osc][MAX_TABLE_SIZE*position+i];
                h++;
            }
        }
        // mod 1
        bool mod1_post = false;
        if (osc == OSC1) {
            mod1_post = properties->osc1_mod1_post > 0;
        }
        else if (osc == OSC2) {
            mod1_post = properties->osc2_mod1_post > 0;
        }
        else if (osc == OSC3) {
            mod1_post = properties->osc3_mod1_post > 0;
        }
        if (osc == OSC4) {
            mod1_post = properties->osc4_mod1_post > 0;
        }
        if (!mod1_post) {
            mod(voice, osc, mod1, mod1_amt);
        }
        // mod 2
        bool mod2_post = false;
        if (osc == OSC1) {
            mod2_post = properties->osc1_mod2_post > 0;
        }
        else if (osc == OSC2) {
            mod2_post = properties->osc2_mod2_post > 0;
        }
        else if (osc == OSC3) {
            mod2_post = properties->osc3_mod2_post > 0;
        }
        if (osc == OSC4) {
            mod2_post = properties->osc4_mod2_post > 0;
        }
        if (!mod2_post) {
            mod(voice, osc, mod2, mod2_amt);
        }
        // mod 3
        bool mod3_post = false;
        if (osc == OSC1) {
            mod3_post = properties->osc1_mod3_post > 0;
        }
        else if (osc == OSC2) {
            mod3_post = properties->osc2_mod3_post > 0;
        }
        else if (osc == OSC3) {
            mod3_post = properties->osc3_mod3_post > 0;
        }
        if (osc == OSC4) {
            mod3_post = properties->osc4_mod3_post > 0;
        }
        if (!mod3_post) {
            mod(voice, osc, mod3, mod3_amt);
        }
        // harmonics
        apply_harmonics(osc, current_processed_waveform[voice][osc]);
        mod_post_hash[osc] = 0;
        // mod 1
        if (mod1_post) {
            mod(voice, osc, mod1, mod1_amt);
            mod_post_hash[osc] |= 0x01;
        }
        // mod 2
        if (mod2_post) {
            mod(voice, osc, mod2, mod2_amt);
            mod_post_hash[osc] |= 0x02;
        }
        // mod 3
        if (mod3_post) {
            mod(voice, osc, mod3, mod3_amt);
            mod_post_hash[osc] |= 0x04;
        }
        //WriteDebug("Current processed waveform! position = %d, mod1 = %d, mod2 = %d, mod3 = %d, mod1_amt = %d, mod2_amt = %d, mod3_amt = %d\n", position, mod1, mod2, mod3, mod1_amt, mod2_amt, mod3_amt);
    }
    
    inline void mod(int voice, int osc, int mod, int mod_amt) {
        // mod 1
        if (mod == OSC1_MOD1_SELECT_OFF) {
        }
        else if (mod == OSC1_MOD1_SELECT_FM) {
            mod_fm(current_processed_waveform[voice][osc], (TJBox_Float32)mod_amt/MOD_AMT_MAX);
        }
        else if (mod == OSC1_MOD1_SELECT_PD) {
            mod_pd(current_processed_waveform[voice][osc], (TJBox_Float32)mod_amt/MOD_AMT_MAX);
        }
        else if (mod == OSC1_MOD1_SELECT_RM) {
            mod_rm(current_processed_waveform[voice][osc], (TJBox_Float32)mod_amt/MOD_AMT_MAX);
        }
        else if (mod == OSC1_MOD1_SELECT_SYNC) {
            mod_hard_sync(current_processed_waveform[voice][osc], (TJBox_Float32)mod_amt/MOD_AMT_MAX);
        }
        else if (mod == OSC1_MOD1_SELECT_INV) {
            mod_inv(current_processed_waveform[voice][osc], (TJBox_Float32)mod_amt/MOD_AMT_MAX);
        }
        else if (mod == OSC1_MOD1_SELECT_REV) {
            mod_rev(current_processed_waveform[voice][osc], (TJBox_Float32)mod_amt/MOD_AMT_MAX);
        }
        else if (mod == OSC1_MOD1_SELECT_DEC) {
            mod_dec(current_processed_waveform[voice][osc], (TJBox_Float32)mod_amt/MOD_AMT_MAX);
        }
        else if (mod == OSC1_MOD1_SELECT_QUAN) {
            mod_quan(current_processed_waveform[voice][osc], (TJBox_Float32)mod_amt/MOD_AMT_MAX);
        }
        else if (mod == OSC1_MOD1_SELECT_CLIP) {
            mod_clip(current_processed_waveform[voice][osc], (TJBox_Float32)mod_amt/MOD_AMT_MAX);
        }
        else if (mod == OSC1_MOD1_SELECT_FOLD) {
            mod_fold(current_processed_waveform[voice][osc], (TJBox_Float32)mod_amt/MOD_AMT_MAX);
        }
        else if (mod == OSC1_MOD1_SELECT_SAT) {
            mod_sat(current_processed_waveform[voice][osc], (TJBox_Float32)mod_amt/MOD_AMT_MAX);
        }
        else if (mod == OSC1_MOD1_SELECT_PINCH) {
            mod_pinch(current_processed_waveform[voice][osc], (TJBox_Float32)mod_amt/MOD_AMT_MAX);
        }
        else if (mod == OSC1_MOD1_SELECT_GATE) {
            mod_gate(current_processed_waveform[voice][osc], (TJBox_Float32)mod_amt/MOD_AMT_MAX);
        }
        else if (mod == OSC1_MOD1_SELECT_JUNO) {
            mod_juno(current_processed_waveform[voice][osc], (TJBox_Float32)mod_amt/MOD_AMT_MAX);
        }
        else if (mod == OSC1_MOD1_SELECT_MIRROR) {
            mod_soft_sync(current_processed_waveform[voice][osc], (TJBox_Float32)mod_amt/MOD_AMT_MAX);
        }
        else if (mod == OSC1_MOD1_SELECT_ZOOM) {
            mod_down_sync(current_processed_waveform[voice][osc], (TJBox_Float32)mod_amt/MOD_AMT_MAX);
        }
        else if (mod == OSC1_MOD1_SELECT_WRAP) {
            mod_wrap(current_processed_waveform[voice][osc], (TJBox_Float32)mod_amt/MOD_AMT_MAX);
        }
        else if (mod == OSC1_MOD1_SELECT_LP) {
            mod_lag(current_processed_waveform[voice][osc], (TJBox_Float32)mod_amt/MOD_AMT_MAX);
        }
        else if (mod == OSC1_MOD1_SELECT_HP) {
            mod_hp(current_processed_waveform[voice][osc], (TJBox_Float32)mod_amt/MOD_AMT_MAX);
        }
        else if (mod == OSC1_MOD1_SELECT_PHASE) {
            mod_phase(current_processed_waveform[voice][osc], (TJBox_Float32)mod_amt/MOD_AMT_MAX);
        }
        else if (mod == OSC1_MOD1_SELECT_IN) {
            mod_squeeze(current_processed_waveform[voice][osc], (TJBox_Float32)mod_amt/MOD_AMT_MAX);
        }
        else if (mod == OSC1_MOD1_SELECT_OUT) {
            mod_expand(current_processed_waveform[voice][osc], (TJBox_Float32)mod_amt/MOD_AMT_MAX);
        }
        else if (mod == OSC1_MOD1_SELECT_SINE) {
            mod_sine(current_processed_waveform[voice][osc], (TJBox_Float32)mod_amt/MOD_AMT_MAX);
        }
        else if (mod == OSC1_MOD1_SELECT_EVEN) {
            mod_even(current_processed_waveform[voice][osc], (TJBox_Float32)mod_amt/MOD_AMT_MAX);
        }
        else if (mod == OSC1_MOD1_SELECT_ODD) {
            mod_odd(current_processed_waveform[voice][osc], (TJBox_Float32)mod_amt/MOD_AMT_MAX);
        }
    }
 
    inline void mod_sine(TJBox_Float32 *waveform, TJBox_Float32 amount) {
        TJBox_Float32 gain = 0.01f + 3.24f*amount;
        for (int i = 0; i < MIN_TABLE_SIZE<<properties->table_size; i++) {
            if (gain < 1.0f/(2.0f*PI)) {
                waveform[i] = sin_lookup(gain*waveform[i])/(2.0f*PI*gain);
            }
            else {
                waveform[i] = sin_lookup(gain*waveform[i]);
            }
        }
    }
    
    inline void mod_expand(TJBox_Float32 *waveform, TJBox_Float32 amount) {
        TJBox_Float32 output[MAX_TABLE_SIZE];
        for (int i = 0; i < MAX_TABLE_SIZE; i++) {
            output[i] = 0.0;
        }
        for (int i = 0; i < MIN_TABLE_SIZE<<properties->table_size; i++) {
            TJBox_Float32 x = 2*((TJBox_Float32)i/(MIN_TABLE_SIZE<<properties->table_size)) - 1.0f;
            TJBox_Float32 divider = 0.01f + 4.2f*amount;
            TJBox_Float32 gain = tanh_lookup(divider);
            TJBox_Float32 curve = atanh(gain*x)/divider;
            curve = 0.5f*(curve + 1.0f);
            TJBox_Float32 location = (MIN_TABLE_SIZE<<properties->table_size)*curve;
            int loc_int_0 = (int)location;
            TJBox_Float32 frac = location - loc_int_0;
            int loc_int_1 = loc_int_0 + 1;
            loc_int_0 %= MIN_TABLE_SIZE<<properties->table_size;
            loc_int_1 %= MIN_TABLE_SIZE<<properties->table_size;
            if (loc_int_0 < 0) {
                loc_int_0 += MIN_TABLE_SIZE<<properties->table_size;
            }
            if (loc_int_1 < 0) {
                loc_int_1 += MIN_TABLE_SIZE<<properties->table_size;
            }
            output[i] = (1 - frac)*waveform[loc_int_0] +  frac*waveform[loc_int_1];
        }
        for (int i = 0; i < MIN_TABLE_SIZE<<properties->table_size; i++) {
            waveform[i] = output[i];
        }
    }
    
    inline void mod_squeeze(TJBox_Float32 *waveform, TJBox_Float32 amount) {
        TJBox_Float32 output[MAX_TABLE_SIZE];
        for (int i = 0; i < MAX_TABLE_SIZE; i++) {
            output[i] = 0.0;
        }
        for (int i = 0; i < MIN_TABLE_SIZE<<properties->table_size; i++) {
            TJBox_Float32 x = 2*((TJBox_Float32)i/(MIN_TABLE_SIZE<<properties->table_size)) - 1.0f;
            TJBox_Float32 curve = tanh_lookup(10*(amount+0.001f)*x)/tanh_lookup(10*(amount+0.001f));
            curve = 0.5f*(curve + 1.0f);
            TJBox_Float32 location = (MIN_TABLE_SIZE<<properties->table_size)*curve;
            int loc_int_0 = (int)location;
            TJBox_Float32 frac = location - loc_int_0;
            int loc_int_1 = loc_int_0 + 1;
            loc_int_0 %= MIN_TABLE_SIZE<<properties->table_size;
            loc_int_1 %= MIN_TABLE_SIZE<<properties->table_size;
            if (loc_int_0 < 0) {
                loc_int_0 += MIN_TABLE_SIZE<<properties->table_size;
            }
            if (loc_int_1 < 0) {
                loc_int_1 += MIN_TABLE_SIZE<<properties->table_size;
            }
            output[i] = (1 - frac)*waveform[loc_int_0] +  frac*waveform[loc_int_1];
        }
        for (int i = 0; i < MIN_TABLE_SIZE<<properties->table_size; i++) {
            waveform[i] = output[i];
        }
    }
    
    inline void mod_phase(TJBox_Float32 *waveform, TJBox_Float32 amount) {
        TJBox_Float32 output[MAX_TABLE_SIZE];
        for (int i = 0; i < MAX_TABLE_SIZE; i++) {
            output[i] = 0.0;
        }
        for (int i = 0; i < MIN_TABLE_SIZE<<properties->table_size; i++) {
            TJBox_Float32 offset = amount*(MIN_TABLE_SIZE<<properties->table_size);
            TJBox_Float32 location = i + offset;
            int loc_int_0 = (int)location;
            TJBox_Float32 frac = location - loc_int_0;
            int loc_int_1 = loc_int_0 + 1;
            loc_int_0 %= MIN_TABLE_SIZE<<properties->table_size;
            loc_int_1 %= MIN_TABLE_SIZE<<properties->table_size;
            if (loc_int_0 < 0) {
                loc_int_0 += MIN_TABLE_SIZE<<properties->table_size;
            }
            if (loc_int_1 < 0) {
                loc_int_1 += MIN_TABLE_SIZE<<properties->table_size;
            }
            output[i] = (1 - frac)*waveform[loc_int_0] +  frac*waveform[loc_int_1];
        }
        for (int i = 0; i < MIN_TABLE_SIZE<<properties->table_size; i++) {
            waveform[i] = output[i];
        }
    }
    
    inline void mod_wrap(TJBox_Float32 *waveform, TJBox_Float32 amount) {
        for (int i = 0; i < MIN_TABLE_SIZE<<properties->table_size; i++) {
            waveform[i] *= 1.0f + 5.0f*amount; // gain
            while (waveform[i] > 1.0f) {
                waveform[i] -= 2.0f;
            }
            while (waveform[i] < -1.0f) {
                waveform[i] += 2.0f;
            }
        }
    }
    
    inline void mod_lag(TJBox_Float32 *waveform, TJBox_Float32 amount) {
        TJBox_Float32 output[MAX_TABLE_SIZE];
        for (int i = 0; i < MAX_TABLE_SIZE; i++) {
            output[i] = 0.0;
        }
        lag->reset();
        TJBox_Float32 abs_max = 1e-8f;
        for (int times = 0; times < 3; times++) {
            abs_max = 1e-8f;
            for (int i = 0; i < MIN_TABLE_SIZE<<properties->table_size; i++) {
                output[i] = lag->tick(MIN_TABLE_SIZE<<properties->table_size, 1, 0.1f*amount, waveform[i]);
                if (my_fabs(output[i]) > abs_max) {
                    abs_max = my_fabs(output[i]);
                }
            }
        }
        for (int i = 0; i < MIN_TABLE_SIZE<<properties->table_size; i++) {
            waveform[i] = output[i]/abs_max;
        }
    }
    
    inline void mod_hp(TJBox_Float32 *waveform, TJBox_Float32 amount) {
        TJBox_Float32 output[MAX_TABLE_SIZE];
        for (int i = 0; i < MAX_TABLE_SIZE; i++) {
            output[i] = 0.0;
        }
        lag->reset();
        TJBox_Float32 abs_max = 1e-8f;
        TJBox_Float32 a = 1.0f - 0.1f*amount;
        for (int i = 0; i < properties->table_size; i++) {
            a = sqrt(a);
        }
        for (int times = 0; times < 3; times++) {
            abs_max = 1e-8f;
            for (int i = 0; i < MIN_TABLE_SIZE<<properties->table_size; i++) {
                output[i] = waveform[i] - lag->tick_a(a, waveform[i]);
                if (my_fabs(output[i]) > abs_max) {
                    abs_max = my_fabs(output[i]);
                }
            }
        }
        for (int i = 0; i < MIN_TABLE_SIZE<<properties->table_size; i++) {
            waveform[i] = output[i]/abs_max;
        }
    }
    
    inline void mod_fm(TJBox_Float32 *waveform, TJBox_Float32 amount) {
        TJBox_Float32 output[MAX_TABLE_SIZE];
        for (int i = 0; i < MAX_TABLE_SIZE; i++) {
            output[i] = 0.0;
        }
        for (int i = 0; i < MIN_TABLE_SIZE<<properties->table_size; i++) {
            TJBox_Float32 offset = 8192*amount*fm_sin_table[i*MAX_TABLE_SIZE/(MIN_TABLE_SIZE<<properties->table_size)]/(4>>properties->table_size);
            TJBox_Float32 location = i + offset;
            int loc_int_0 = (int)location;
            TJBox_Float32 frac = location - loc_int_0;
            int loc_int_1 = loc_int_0 + 1;
            loc_int_0 %= MIN_TABLE_SIZE<<properties->table_size;
            loc_int_1 %= MIN_TABLE_SIZE<<properties->table_size;
            if (loc_int_0 < 0) {
                loc_int_0 += MIN_TABLE_SIZE<<properties->table_size;
            }
            if (loc_int_1 < 0) {
                loc_int_1 += MIN_TABLE_SIZE<<properties->table_size;
            }
            output[i] = (1 - frac)*waveform[loc_int_0] +  frac*waveform[loc_int_1];
        }
        for (int i = 0; i < MIN_TABLE_SIZE<<properties->table_size; i++) {
            waveform[i] = output[i];
        }
    }
    
    inline void mod_pd(TJBox_Float32 *waveform, TJBox_Float32 amount) {
        TJBox_Float32 output[MAX_TABLE_SIZE];
        for (int i = 0; i < MAX_TABLE_SIZE; i++) {
            output[i] = 0.0;
        }
        TJBox_Float32 offset = 0.0;
        TJBox_Float32 down_slope = 0.0;
        for (int i = 0; i < MIN_TABLE_SIZE<<properties->table_size; i++) {
            TJBox_Float32 location = i + offset;
            int loc_int_0 = (int)location;
            TJBox_Float32 frac = location - loc_int_0;
            int loc_int_1 = loc_int_0 + 1;
            loc_int_0 %= MIN_TABLE_SIZE<<properties->table_size;
            loc_int_1 %= MIN_TABLE_SIZE<<properties->table_size;
            if (loc_int_0 < 0) {
                loc_int_0 += MIN_TABLE_SIZE<<properties->table_size;
            }
            if (loc_int_1 < 0) {
                loc_int_1 += MIN_TABLE_SIZE<<properties->table_size;
            }
            output[i] = (1 - frac)*waveform[loc_int_0] +  frac*waveform[loc_int_1];
            if (i + offset < (MIN_TABLE_SIZE<<properties->table_size)/2-1) {
                offset += 10.0f*amount;
                down_slope = offset/((MIN_TABLE_SIZE<<properties->table_size)-2 - i);
            }
            else {
                offset -= down_slope;
            }
        }
        for (int i = 0; i < MIN_TABLE_SIZE<<properties->table_size; i++) {
            waveform[i] = output[i];
        }
    }
    
    inline void mod_hard_sync(TJBox_Float32 *waveform, TJBox_Float32 amount) {
        TJBox_Float32 output[MAX_TABLE_SIZE];
        for (int i = 0; i < MAX_TABLE_SIZE; i++) {
            output[i] = 0.0;
        }
        TJBox_Float32 offset = 0.0;
        for (int i = 0; i < MIN_TABLE_SIZE<<properties->table_size; i++) {
            TJBox_Float32 location = i + offset;
            int loc_int_0 = (int)location;
            TJBox_Float32 frac = location - loc_int_0;
            int loc_int_1 = loc_int_0 + 1;
            loc_int_0 %= MIN_TABLE_SIZE<<properties->table_size;
            loc_int_1 %= MIN_TABLE_SIZE<<properties->table_size;
            if (loc_int_0 < 0) {
                loc_int_0 += MIN_TABLE_SIZE<<properties->table_size;
            }
            if (loc_int_1 < 0) {
                loc_int_1 += MIN_TABLE_SIZE<<properties->table_size;
            }
            output[i] = (1 - frac)*waveform[loc_int_0] +  frac*waveform[loc_int_1];
            offset += 8.5f*amount;
        }
        for (int i = 0; i < MIN_TABLE_SIZE<<properties->table_size; i++) {
            waveform[i] = output[i];
        }
    }
    
    inline void mod_down_sync(TJBox_Float32 *waveform, TJBox_Float32 amount) {
        TJBox_Float32 output[MAX_TABLE_SIZE];
        for (int i = 0; i < MAX_TABLE_SIZE; i++) {
            output[i] = 0.0;
        }
        TJBox_Float32 offset = 0.0;
        for (int i = 0; i < MIN_TABLE_SIZE<<properties->table_size; i++) {
            TJBox_Float32 location = offset;
            int loc_int_0 = (int)location;
            TJBox_Float32 frac = location - loc_int_0;
            int loc_int_1 = loc_int_0 + 1;
            output[i] = (1 - frac)*waveform[loc_int_0] +  frac*waveform[loc_int_1];
            offset += 1.0f/fastpow2(3*amount);
        }
        // save and normalize
        TJBox_Float32 my_min = +1.0;
        TJBox_Float32 my_max = -1.0;
        for (int j = 0; j < MIN_TABLE_SIZE<<properties->table_size; j++) {
            waveform[j] = output[j];
            if (waveform[j] < my_min) {
                my_min = waveform[j];
            }
            if (waveform[j] > my_max) {
                my_max = waveform[j];
            }
        }
        // x = x - (x_max + x_min)/2;
        if (my_max - my_min > 1e-4) {
            for (int j = 0; j < MIN_TABLE_SIZE<<properties->table_size; j++) {
                waveform[j] = waveform[j] - (my_max + my_min)/2;
            }
        }
        // x_max = max(x);
        TJBox_Float32 my_abs_max = 0.0;
        for (int j = 0; j < MIN_TABLE_SIZE<<properties->table_size; j++) {
            if (my_fabs(waveform[j]) > my_abs_max) {
                my_abs_max = my_fabs(waveform[j]);
            }
        }
        // x = x/x_max;
        if (my_abs_max > 0.0) {
            for (int j = 0; j < MIN_TABLE_SIZE<<properties->table_size; j++) {
                waveform[j] = waveform[j]/my_abs_max;
            }
        }
    }
    
    inline void mod_soft_sync(TJBox_Float32 *waveform, TJBox_Float32 amount) {
        TJBox_Float32 output[MAX_TABLE_SIZE];
        for (int i = 0; i < MAX_TABLE_SIZE; i++) {
            output[i] = 0.0;
        }
        TJBox_Float32 offset = 0.0;
        for (int i = 0; i < MIN_TABLE_SIZE<<properties->table_size; i++) {
            TJBox_Float32 location = i + offset - 8.5f*amount*0.5f*(MIN_TABLE_SIZE<<properties->table_size);
            int loc_int_0 = (int)location;
            if (location < 0) {
                loc_int_0 -= 1;
            }
            TJBox_Float32 frac = location - loc_int_0;
            int loc_int_1 = loc_int_0 + 1;
            loc_int_0 %= MIN_TABLE_SIZE<<properties->table_size;
            loc_int_1 %= MIN_TABLE_SIZE<<properties->table_size;
            if (loc_int_0 < 0) {
                loc_int_0 += MIN_TABLE_SIZE<<properties->table_size;
            }
            if (loc_int_1 < 0) {
                loc_int_1 += MIN_TABLE_SIZE<<properties->table_size;
            }
            if (location >= (MIN_TABLE_SIZE<<properties->table_size)) {
                loc_int_0 = (MIN_TABLE_SIZE<<properties->table_size) - 1 - loc_int_0;
                loc_int_1 = (MIN_TABLE_SIZE<<properties->table_size) - 1 - loc_int_1;
            }
            output[i] = (1 - frac)*waveform[loc_int_0] +  frac*waveform[loc_int_1];
            offset += 8.5f*amount;
        }
        for (int i = 0; i < MIN_TABLE_SIZE<<properties->table_size; i++) {
            waveform[i] = output[i];
        }
    }
    
    inline void mod_rm(TJBox_Float32 *waveform, TJBox_Float32 amount) {
        TJBox_Float32 table_size = (TJBox_Float32)(MIN_TABLE_SIZE<<properties->table_size);
        for (int i = 0; i < MIN_TABLE_SIZE<<properties->table_size; i++) {
            waveform[i] = (1.0f - amount)*waveform[i] + amount*sin_lookup(i/table_size)*waveform[i];
        }
    }
    
    inline void mod_inv(TJBox_Float32 *waveform, TJBox_Float32 amount) {
        for (int i = 0; i < MIN_TABLE_SIZE<<properties->table_size; i++) {
            if (i < (MIN_TABLE_SIZE<<properties->table_size)*amount) {
                waveform[i] = -waveform[i];
            }
        }
    }
    
    inline void mod_rev(TJBox_Float32 *waveform, TJBox_Float32 amount) {
        TJBox_Float32 output[MAX_TABLE_SIZE];
        for (int i = 0; i < MAX_TABLE_SIZE; i++) {
            output[i] = 0.0;
        }
        for (int i = 0; i < MIN_TABLE_SIZE<<properties->table_size; i++) {
            if (i < (MIN_TABLE_SIZE<<properties->table_size)*amount) {
                output[i] = waveform[(MIN_TABLE_SIZE<<properties->table_size)-1-i];
            }
            else {
                output[i] = waveform[i];
            }
        }
        for (int i = 0; i < MIN_TABLE_SIZE<<properties->table_size; i++) {
            waveform[i] = output[i];
        }
    }
    
    inline void mod_dec(TJBox_Float32 *waveform, TJBox_Float32 amount) {
        TJBox_Float32 output[MAX_TABLE_SIZE];
        for (int i = 0; i < MAX_TABLE_SIZE; i++) {
            output[i] = 0.0;
        }
        int dec = 1 + (int)(512.0f*amount/(4>>properties->table_size));
        for (int i = 0; i < MIN_TABLE_SIZE<<properties->table_size; i++) {
            int loc = dec*(i/dec);
            output[i] = waveform[loc];
        }
        for (int i = 0; i < MIN_TABLE_SIZE<<properties->table_size; i++) {
            waveform[i] = output[i];
        }
    }
    
    inline void mod_quan(TJBox_Float32 *waveform, TJBox_Float32 amount) {
        TJBox_Float32 number_of_levels = fastpow2(7.0f - 6.5f*amount);
        TJBox_Float32 level_size = 2.0f/number_of_levels;
        for (int i = 0; i < MIN_TABLE_SIZE<<properties->table_size; i++) {
            int my_level = my_floor((waveform[i] + 0.5*level_size)/level_size); // round
            waveform[i] = my_level*level_size; // midtread
        }
    }
    
    inline void mod_clip(TJBox_Float32 *waveform, TJBox_Float32 amount) {
        for (int i = 0; i < MIN_TABLE_SIZE<<properties->table_size; i++) {
            waveform[i] *= 1.0f + 5.0f*amount; // gain
            if (waveform[i] > 1.0f) {
                waveform[i] = 1.0f;
            }
            else if (waveform[i] < -1.0f) {
                waveform[i] = -1.0f;
            }
        }
    }
    
    inline void mod_fold(TJBox_Float32 *waveform, TJBox_Float32 amount) {
        for (int i = 0; i < MIN_TABLE_SIZE<<properties->table_size; i++) {
            waveform[i] *= 1.0f + 8.0f*amount; // gain
            while (waveform[i] > 1.0f || waveform[i] < -1.0f) {
                if (waveform[i] > 1.0f) {
                    waveform[i] = 1.0f - (waveform[i] - 1.0f);
                }
                if (waveform[i] < -1.0f) {
                    waveform[i] = -1.0f + (-1.0f - waveform[i]);
                }
            }
        }
    }
    
    inline void mod_gate(TJBox_Float32 *waveform, TJBox_Float32 amount) {
        for (int i = 0; i < MIN_TABLE_SIZE<<properties->table_size; i++) {
            if (i < amount*(MIN_TABLE_SIZE<<properties->table_size)) {
                waveform[i] = -1.0f;
            }
        }
    }
    
    inline void mod_juno(TJBox_Float32 *waveform, TJBox_Float32 amount) {
        for (int i = 0; i < MIN_TABLE_SIZE<<properties->table_size; i++) {
            if (i < amount*(MIN_TABLE_SIZE<<properties->table_size)/2) {
                waveform[i] = -1.0f;
            }
            if (i >= (MIN_TABLE_SIZE<<properties->table_size)/2 && i < (MIN_TABLE_SIZE<<properties->table_size)/2 + amount*(MIN_TABLE_SIZE<<properties->table_size)/2) {
                waveform[i] = -1.0f;
            }
        }
    }
    
    inline void mod_sat(TJBox_Float32 *waveform, TJBox_Float32 amount) {
        TJBox_Float32 divider = tanh_lookup(0.2f + 5.0f*amount);
        for (int i = 0; i < MIN_TABLE_SIZE<<properties->table_size; i++) {
            waveform[i] = tanh_lookup((0.2f + 5.0f*amount)*waveform[i])/divider;
        }
    }
    
    inline void mod_pinch(TJBox_Float32 *waveform, TJBox_Float32 amount) {
        TJBox_Float32 abs_max = 0.0;
        for (int i = 0; i < MIN_TABLE_SIZE<<properties->table_size; i++) {
            if (my_fabs(waveform[i]) > abs_max) {
                abs_max = my_fabs(waveform[i]);
            }
        }
        TJBox_Float32 divider = 0.2f + 5.0f*amount;
        TJBox_Float32 gain = tanh_lookup(divider);
        for (int i = 0; i < MIN_TABLE_SIZE<<properties->table_size; i++) {
            if (abs_max > 0.0) {
                waveform[i] = atanh(gain*waveform[i]/abs_max)/divider;
            }
        }
    }
    
    inline void mod_even(TJBox_Float32 *waveform, TJBox_Float32 amount) {
        //JBox_FFTRealForward(9+properties->table_size, waveform);
        kiss_fft_cpx waveform_complex[MAX_TABLE_SIZE/2+1];
        for (int k = 0; k < MAX_TABLE_SIZE / 2 + 1; k++) {
            waveform_complex[k].r = 0.0;
            waveform_complex[k].i = 0.0;
        }
        if (properties->table_size == 0) {
            kiss_fftr(fft_cfg_0, waveform, waveform_complex);
        }
        else if (properties->table_size == 1) {
            kiss_fftr(fft_cfg_1, waveform, waveform_complex);
        }
        else if (properties->table_size == 2) {
            kiss_fftr(fft_cfg_2, waveform, waveform_complex);
        }
        for (int i = 1; i < (MIN_TABLE_SIZE<<properties->table_size)/2; i++) {
            if ((i+1) % 2 == 0) {
                complex_t complex_value;
                complex_value.a = waveform_complex[i].r;
                complex_value.b = waveform_complex[i].i;
                complex_value.calc_polar();
                complex_value.mag *= (1.0f - amount);
                complex_value.calc_cartesian();
                waveform_complex[i].r = complex_value.a;
                waveform_complex[i].i = complex_value.b;
            }
        }
        //JBox_FFTRealInverse(9+properties->table_size, waveform);
        if (properties->table_size == 0) {
			kiss_fftri(ifft_cfg_0, waveform_complex, waveform);
		}
		else if (properties->table_size == 1) {
			kiss_fftri(ifft_cfg_1, waveform_complex, waveform);
		}
		else if (properties->table_size == 2) {
			kiss_fftri(ifft_cfg_2, waveform_complex, waveform);
		}
        // normalize
        TJBox_Float32 my_min = +1.0;
        TJBox_Float32 my_max = -1.0;
        for (int j = 0; j < MIN_TABLE_SIZE<<properties->table_size; j++) {
            if (waveform[j] < my_min) {
                my_min = waveform[j];
            }
            if (waveform[j] > my_max) {
                my_max = waveform[j];
            }
        }
        // x = x - (x_max + x_min)/2;
        if (my_max - my_min > 1e-4) {
            for (int j = 0; j < MIN_TABLE_SIZE<<properties->table_size; j++) {
                waveform[j] = waveform[j] - (my_max + my_min)/2;
            }
        }
        // x_max = max(x);
        TJBox_Float32 my_abs_max = 0.0;
        for (int j = 0; j < MIN_TABLE_SIZE<<properties->table_size; j++) {
            if (my_fabs(waveform[j]) > my_abs_max) {
                my_abs_max = my_fabs(waveform[j]);
            }
        }
        // x = x/x_max;
        if (my_abs_max > 0.0) {
            for (int j = 0; j < MIN_TABLE_SIZE<<properties->table_size; j++) {
                waveform[j] = waveform[j]/my_abs_max;
            }
        }
    }

    inline void mod_odd(TJBox_Float32 *waveform, TJBox_Float32 amount) {
        //JBox_FFTRealForward(9+properties->table_size, waveform);
        kiss_fft_cpx waveform_complex[MAX_TABLE_SIZE/2+1];
        for (int k = 0; k < MAX_TABLE_SIZE / 2 + 1; k++) {
            waveform_complex[k].r = 0.0;
            waveform_complex[k].i = 0.0;
        }
        if (properties->table_size == 0) {
            kiss_fftr(fft_cfg_0, waveform, waveform_complex);
        }
        else if (properties->table_size == 1) {
            kiss_fftr(fft_cfg_1, waveform, waveform_complex);
        }
        else if (properties->table_size == 2) {
            kiss_fftr(fft_cfg_2, waveform, waveform_complex);
        }
        for (int i = 1; i < (MIN_TABLE_SIZE<<properties->table_size)/2; i++) {
            if ((i+0) % 2 == 0) {
                complex_t complex_value;
                complex_value.a = waveform_complex[i].r;
                complex_value.b = waveform_complex[i].i;
                complex_value.calc_polar();
                complex_value.mag *= (1.0f - amount);
                complex_value.calc_cartesian();
                waveform_complex[i].r = complex_value.a;
                waveform_complex[i].i = complex_value.b;
            }
        }
        //JBox_FFTRealInverse(9+properties->table_size, waveform);
        if (properties->table_size == 0) {
			kiss_fftri(ifft_cfg_0, waveform_complex, waveform);
		}
		else if (properties->table_size == 1) {
			kiss_fftri(ifft_cfg_1, waveform_complex, waveform);
		}
		else if (properties->table_size == 2) {
			kiss_fftri(ifft_cfg_2, waveform_complex, waveform);
		}
        // normalize
        TJBox_Float32 my_min = +1.0;
        TJBox_Float32 my_max = -1.0;
        for (int j = 0; j < MIN_TABLE_SIZE<<properties->table_size; j++) {
            if (waveform[j] < my_min) {
                my_min = waveform[j];
            }
            if (waveform[j] > my_max) {
                my_max = waveform[j];
            }
        }
        // x = x - (x_max + x_min)/2;
        if (my_max - my_min > 1e-4) {
            for (int j = 0; j < MIN_TABLE_SIZE<<properties->table_size; j++) {
                waveform[j] = waveform[j] - (my_max + my_min)/2;
            }
        }
        // x_max = max(x);
        TJBox_Float32 my_abs_max = 0.0;
        for (int j = 0; j < MIN_TABLE_SIZE<<properties->table_size; j++) {
            if (my_fabs(waveform[j]) > my_abs_max) {
                my_abs_max = my_fabs(waveform[j]);
            }
        }
        // x = x/x_max;
        if (my_abs_max > 0.0) {
            for (int j = 0; j < MIN_TABLE_SIZE<<properties->table_size; j++) {
                waveform[j] = waveform[j]/my_abs_max;
            }
        }
    }
    
    void load_gui_harmonics(int osc, float *magnitudes_from_gui, float *phases_from_gui) {
        magnitudes_total[osc] = 0.0;
        magnitudes_hash[osc] = 0.0;
        phases_hash[osc] = 0.0;
        for (int i = 0; i < NUM_GUI_HARMONICS; i++) {
            magnitudes[osc][i] = magnitudes_from_gui[i];
            phases[osc][i] = phases_from_gui[i];
            magnitudes_total[osc] += magnitudes[osc][i];
            magnitudes_hash[osc] += (2*i+1)*magnitudes[osc][i] + (2*i+1)*phases[osc][i];
            phases_hash[osc] += (2*i+1)*phases[osc][i] + (2*i+1)*phases[osc][i];
        }
    }
    
    inline void apply_harmonics(int osc, TJBox_Float32 *waveform) {
        TJBox_Float32 output[MAX_TABLE_SIZE];
        for (int i = 0; i < MAX_TABLE_SIZE; i++) {
            output[i] = 0.0;
        }
        TJBox_Float32 my_min = +1.0;
        TJBox_Float32 my_max = -1.0;
        for (int j = 0; j < NUM_GUI_HARMONICS; j++) {
            if (magnitudes[osc][j] > 0.0) {
                int incr = j + 1;
                int k = (int)((MIN_TABLE_SIZE<<properties->table_size)*phases[osc][j] + 0.5f);
                for (int i = 0; i < MIN_TABLE_SIZE<<properties->table_size; i++) {
                    if (k >= MIN_TABLE_SIZE<<properties->table_size) {
                        k %= MIN_TABLE_SIZE<<properties->table_size;
                    }
                    output[i] += magnitudes[osc][j]*waveform[k];
                    if (output[j] < my_min) {
                        my_min = output[j];
                    }
                    if (output[j] > my_max) {
                        my_max = output[j];
                    }
                    k += incr;
                }
            }
        }
        if (properties->version > 0) {
            // normalize
            for (int j = 0; j < MIN_TABLE_SIZE<<properties->table_size; j++) {
                if (output[j] < my_min) {
                    my_min = output[j];
                }
                if (output[j] > my_max) {
                    my_max = output[j];
                }
            }
            // x = x - (x_max + x_min)/2;
            if (my_max - my_min > 1e-4) {
                for (int j = 0; j < MIN_TABLE_SIZE<<properties->table_size; j++) {
                    output[j] = output[j] - (my_max + my_min)/2;
                }
            }
            // x_max = max(x);
            TJBox_Float32 my_abs_max = 0.0;
            for (int j = 0; j < MIN_TABLE_SIZE<<properties->table_size; j++) {
                if (my_fabs(output[j]) > my_abs_max) {
                    my_abs_max = my_fabs(output[j]);
                }
            }
            // x = x/x_max;
            if (my_abs_max > 0.0) {
                for (int j = 0; j < MIN_TABLE_SIZE<<properties->table_size; j++) {
                    waveform[j] = output[j]/my_abs_max;
                }
            }
            else {
                for (int j = 0; j < MIN_TABLE_SIZE<<properties->table_size; j++) {
                    waveform[j] = 0.0;
                }
            }
        }
        else {
            // legacy
            if (magnitudes_total[osc] > 0.0f) {
                TJBox_Float32 scale = 1.0f/magnitudes_total[osc];
                for (int i = 0; i < MIN_TABLE_SIZE<<properties->table_size; i++) {
                    waveform[i] = scale*output[i];
                }
            }
            else {
                for (int i = 0; i < MIN_TABLE_SIZE<<properties->table_size; i++) {
                    waveform[i] = 0.0;
                }
            }
        }
    }
};

/*
 // Additive Filter
 int j = 0;
 int k = 0;
 TJBox_Float32 loop_times = 1.0f;
 while (1) {
 for (int i = 0; i < loop_times; i++) {
 if (2*k+2 > 2046) {
 break;
 }
 complex_t complex_value;
 complex_value.a = current_processed_waveform_fft[osc][2*k+2];
 complex_value.b = current_processed_waveform_fft[osc][2*k+3];
 complex_value.calc_polar();
 complex_value.mag *= magnitudes[osc][j];
 complex_value.arg += phases[osc][j];
 complex_value.calc_cartesian();
 current_processed_waveform_fft[osc][2*k+2] = complex_value.a;
 current_processed_waveform_fft[osc][2*k+3] = complex_value.b;
 k++;
 
 }
 if (2*k+2 > 2046) {
 break;
 }
 j++;
 loop_times *= 1.24f;
 }
 */
