#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include "kiss_fftr.h"
#include "types.h"
#include "simd.h"
#include "properties.h"
#include "sin.h"
#include "tanh.h"
#include "complex.h"
#include "circular.h"
#include "oversample.h"
#include "wavetables.h"

TJBox_Float32 wavetables_t::raw_waveform_interp(int osc, int pos, TJBox_Float32 index) {
    while (index < 0) {
        index += MIN_TABLE_SIZE<<properties->table_size;
    }
    while (index >= MIN_TABLE_SIZE<<properties->table_size) {
        index -= MIN_TABLE_SIZE<<properties->table_size;
    }
    int i = (int)index;
    TJBox_Float32 frac = index - i;
    if (i == (MIN_TABLE_SIZE<<properties->table_size)-1) {
        return (1.0f - frac)*raw_waveforms[osc][(MIN_TABLE_SIZE<<properties->table_size)*pos+(MIN_TABLE_SIZE<<properties->table_size)-1] + frac*raw_waveforms[osc][(MIN_TABLE_SIZE<<properties->table_size)*pos+0];
    }
    else {
        return (1.0f - frac)*raw_waveforms[osc][(MIN_TABLE_SIZE<<properties->table_size)*pos+i] + frac*raw_waveforms[osc][(MIN_TABLE_SIZE<<properties->table_size)*pos+i+1];
    }
}

TJBox_Float32 wavetables_t::processed_waveform_interp(int voice, int osc, TJBox_Float32 index) {
    while (index < 0) {
        index += MIN_TABLE_SIZE<<properties->table_size;
    }
    while (index >= MIN_TABLE_SIZE<<properties->table_size) {
        index -= MIN_TABLE_SIZE<<properties->table_size;
    }
    int i = (int)index;
    TJBox_Float32 frac = index - i;
	TJBox_Float32 output;
    if (i == (MIN_TABLE_SIZE<<properties->table_size)-1) {
        output = (1.0f - frac)*current_processed_waveform[voice][osc][(MIN_TABLE_SIZE<<properties->table_size)-1] + frac*current_processed_waveform[voice][osc][0];
    }
    else {
        output = (1.0f - frac)*current_processed_waveform[voice][osc][i] + frac*current_processed_waveform[voice][osc][i+1];
    }
	//WriteDebug("index: %f, output: %f, %f, %f\n", index, output, current_processed_waveform[osc][i], current_processed_waveform[osc][i+1]);
	return output;
}

/*
void wavetables_t::display_raw_waveform(int osc, int pos) {
    if (raw_waveforms[osc] == NULL) {
        return;
    }
    TJBox_Float32 index = -0.5f;
    TJBox_Float32 incr = (MIN_TABLE_SIZE<<properties->table_size)/111.0f;
    outputs->waveform_1 = floorf(4095*(raw_waveform_interp(osc, pos, index)/16 + 0.5f))/4096.0f + floorf(4095*(raw_waveform_interp(osc, pos, index+incr)/16 + 0.5f))/4096.0f/4096.0f;
    index += 2*incr;
    outputs->waveform_2 = floorf(4095*(raw_waveform_interp(osc, pos, index)/16 + 0.5f))/4096.0f + floorf(4095*(raw_waveform_interp(osc, pos, index+incr)/16 + 0.5f))/4096.0f/4096.0f;
    index += 2*incr;
    outputs->waveform_3 = floorf(4095*(raw_waveform_interp(osc, pos, index)/16 + 0.5f))/4096.0f + floorf(4095*(raw_waveform_interp(osc, pos, index+incr)/16 + 0.5f))/4096.0f/4096.0f;
    index += 2*incr;
    outputs->waveform_4 = floorf(4095*(raw_waveform_interp(osc, pos, index)/16 + 0.5f))/4096.0f + floorf(4095*(raw_waveform_interp(osc, pos, index+incr)/16 + 0.5f))/4096.0f/4096.0f;
    index += 2*incr;
    outputs->waveform_5 = floorf(4095*(raw_waveform_interp(osc, pos, index)/16 + 0.5f))/4096.0f + floorf(4095*(raw_waveform_interp(osc, pos, index+incr)/16 + 0.5f))/4096.0f/4096.0f;
    index += 2*incr;
    outputs->waveform_6 = floorf(4095*(raw_waveform_interp(osc, pos, index)/16 + 0.5f))/4096.0f + floorf(4095*(raw_waveform_interp(osc, pos, index+incr)/16 + 0.5f))/4096.0f/4096.0f;
    index += 2*incr;
    outputs->waveform_7 = floorf(4095*(raw_waveform_interp(osc, pos, index)/16 + 0.5f))/4096.0f + floorf(4095*(raw_waveform_interp(osc, pos, index+incr)/16 + 0.5f))/4096.0f/4096.0f;
    index += 2*incr;
    outputs->waveform_8 = floorf(4095*(raw_waveform_interp(osc, pos, index)/16 + 0.5f))/4096.0f + floorf(4095*(raw_waveform_interp(osc, pos, index+incr)/16 + 0.5f))/4096.0f/4096.0f;
    index += 2*incr;
    outputs->waveform_9 = floorf(4095*(raw_waveform_interp(osc, pos, index)/16 + 0.5f))/4096.0f + floorf(4095*(raw_waveform_interp(osc, pos, index+incr)/16 + 0.5f))/4096.0f/4096.0f;
    index += 2*incr;
    outputs->waveform_10 = floorf(4095*(raw_waveform_interp(osc, pos, index)/16 + 0.5f))/4096.0f + floorf(4095*(raw_waveform_interp(osc, pos, index+incr)/16 + 0.5f))/4096.0f/4096.0f;
    index += 2*incr;
    outputs->waveform_11 = floorf(4095*(raw_waveform_interp(osc, pos, index)/16 + 0.5f))/4096.0f + floorf(4095*(raw_waveform_interp(osc, pos, index+incr)/16 + 0.5f))/4096.0f/4096.0f;
    index += 2*incr;
    outputs->waveform_12 = floorf(4095*(raw_waveform_interp(osc, pos, index)/16 + 0.5f))/4096.0f + floorf(4095*(raw_waveform_interp(osc, pos, index+incr)/16 + 0.5f))/4096.0f/4096.0f;
    index += 2*incr;
    outputs->waveform_13 = floorf(4095*(raw_waveform_interp(osc, pos, index)/16 + 0.5f))/4096.0f + floorf(4095*(raw_waveform_interp(osc, pos, index+incr)/16 + 0.5f))/4096.0f/4096.0f;
    index += 2*incr;
    outputs->waveform_14 = floorf(4095*(raw_waveform_interp(osc, pos, index)/16 + 0.5f))/4096.0f + floorf(4095*(raw_waveform_interp(osc, pos, index+incr)/16 + 0.5f))/4096.0f/4096.0f;
    index += 2*incr;
    outputs->waveform_15 = floorf(4095*(raw_waveform_interp(osc, pos, index)/16 + 0.5f))/4096.0f + floorf(4095*(raw_waveform_interp(osc, pos, index+incr)/16 + 0.5f))/4096.0f/4096.0f;
    index += 2*incr;
    outputs->waveform_16 = floorf(4095*(raw_waveform_interp(osc, pos, index)/16 + 0.5f))/4096.0f + floorf(4095*(raw_waveform_interp(osc, pos, index+incr)/16 + 0.5f))/4096.0f/4096.0f;
    index += 2*incr;
    outputs->waveform_17 = floorf(4095*(raw_waveform_interp(osc, pos, index)/16 + 0.5f))/4096.0f + floorf(4095*(raw_waveform_interp(osc, pos, index+incr)/16 + 0.5f))/4096.0f/4096.0f;
    index += 2*incr;
    outputs->waveform_18 = floorf(4095*(raw_waveform_interp(osc, pos, index)/16 + 0.5f))/4096.0f + floorf(4095*(raw_waveform_interp(osc, pos, index+incr)/16 + 0.5f))/4096.0f/4096.0f;
    index += 2*incr;
    outputs->waveform_19 = floorf(4095*(raw_waveform_interp(osc, pos, index)/16 + 0.5f))/4096.0f + floorf(4095*(raw_waveform_interp(osc, pos, index+incr)/16 + 0.5f))/4096.0f/4096.0f;
    index += 2*incr;
    outputs->waveform_20 = floorf(4095*(raw_waveform_interp(osc, pos, index)/16 + 0.5f))/4096.0f + floorf(4095*(raw_waveform_interp(osc, pos, index+incr)/16 + 0.5f))/4096.0f/4096.0f;
    index += 2*incr;
    outputs->waveform_21 = floorf(4095*(raw_waveform_interp(osc, pos, index)/16 + 0.5f))/4096.0f + floorf(4095*(raw_waveform_interp(osc, pos, index+incr)/16 + 0.5f))/4096.0f/4096.0f;
    index += 2*incr;
    outputs->waveform_22 = floorf(4095*(raw_waveform_interp(osc, pos, index)/16 + 0.5f))/4096.0f + floorf(4095*(raw_waveform_interp(osc, pos, index+incr)/16 + 0.5f))/4096.0f/4096.0f;
    index += 2*incr;
    outputs->waveform_23 = floorf(4095*(raw_waveform_interp(osc, pos, index)/16 + 0.5f))/4096.0f + floorf(4095*(raw_waveform_interp(osc, pos, index+incr)/16 + 0.5f))/4096.0f/4096.0f;
    index += 2*incr;
    outputs->waveform_24 = floorf(4095*(raw_waveform_interp(osc, pos, index)/16 + 0.5f))/4096.0f + floorf(4095*(raw_waveform_interp(osc, pos, index+incr)/16 + 0.5f))/4096.0f/4096.0f;
    index += 2*incr;
    outputs->waveform_25 = floorf(4095*(raw_waveform_interp(osc, pos, index)/16 + 0.5f))/4096.0f + floorf(4095*(raw_waveform_interp(osc, pos, index+incr)/16 + 0.5f))/4096.0f/4096.0f;
    index += 2*incr;
    outputs->waveform_26 = floorf(4095*(raw_waveform_interp(osc, pos, index)/16 + 0.5f))/4096.0f + floorf(4095*(raw_waveform_interp(osc, pos, index+incr)/16 + 0.5f))/4096.0f/4096.0f;
    index += 2*incr;
    outputs->waveform_27 = floorf(4095*(raw_waveform_interp(osc, pos, index)/16 + 0.5f))/4096.0f + floorf(4095*(raw_waveform_interp(osc, pos, index+incr)/16 + 0.5f))/4096.0f/4096.0f;
    index += 2*incr;
    outputs->waveform_28 = floorf(4095*(raw_waveform_interp(osc, pos, index)/16 + 0.5f))/4096.0f + floorf(4095*(raw_waveform_interp(osc, pos, index+incr)/16 + 0.5f))/4096.0f/4096.0f;
    index += 2*incr;
    outputs->waveform_29 = floorf(4095*(raw_waveform_interp(osc, pos, index)/16 + 0.5f))/4096.0f + floorf(4095*(raw_waveform_interp(osc, pos, index+incr)/16 + 0.5f))/4096.0f/4096.0f;
    index += 2*incr;
    outputs->waveform_30 = floorf(4095*(raw_waveform_interp(osc, pos, index)/16 + 0.5f))/4096.0f + floorf(4095*(raw_waveform_interp(osc, pos, index+incr)/16 + 0.5f))/4096.0f/4096.0f;
    index += 2*incr;
    outputs->waveform_31 = floorf(4095*(raw_waveform_interp(osc, pos, index)/16 + 0.5f))/4096.0f + floorf(4095*(raw_waveform_interp(osc, pos, index+incr)/16 + 0.5f))/4096.0f/4096.0f;
    index += 2*incr;
    outputs->waveform_32 = floorf(4095*(raw_waveform_interp(osc, pos, index)/16 + 0.5f))/4096.0f + floorf(4095*(raw_waveform_interp(osc, pos, index+incr)/16 + 0.5f))/4096.0f/4096.0f;
    index += 2*incr;
    outputs->waveform_33 = floorf(4095*(raw_waveform_interp(osc, pos, index)/16 + 0.5f))/4096.0f + floorf(4095*(raw_waveform_interp(osc, pos, index+incr)/16 + 0.5f))/4096.0f/4096.0f;
    index += 2*incr;
    outputs->waveform_34 = floorf(4095*(raw_waveform_interp(osc, pos, index)/16 + 0.5f))/4096.0f + floorf(4095*(raw_waveform_interp(osc, pos, index+incr)/16 + 0.5f))/4096.0f/4096.0f;
    index += 2*incr;
    outputs->waveform_35 = floorf(4095*(raw_waveform_interp(osc, pos, index)/16 + 0.5f))/4096.0f + floorf(4095*(raw_waveform_interp(osc, pos, index+incr)/16 + 0.5f))/4096.0f/4096.0f;
    index += 2*incr;
    outputs->waveform_36 = floorf(4095*(raw_waveform_interp(osc, pos, index)/16 + 0.5f))/4096.0f + floorf(4095*(raw_waveform_interp(osc, pos, index+incr)/16 + 0.5f))/4096.0f/4096.0f;
    index += 2*incr;
    outputs->waveform_37 = floorf(4095*(raw_waveform_interp(osc, pos, index)/16 + 0.5f))/4096.0f + floorf(4095*(raw_waveform_interp(osc, pos, index+incr)/16 + 0.5f))/4096.0f/4096.0f;
    index += 2*incr;
    outputs->waveform_38 = floorf(4095*(raw_waveform_interp(osc, pos, index)/16 + 0.5f))/4096.0f + floorf(4095*(raw_waveform_interp(osc, pos, index+incr)/16 + 0.5f))/4096.0f/4096.0f;
    index += 2*incr;
    outputs->waveform_39 = floorf(4095*(raw_waveform_interp(osc, pos, index)/16 + 0.5f))/4096.0f + floorf(4095*(raw_waveform_interp(osc, pos, index+incr)/16 + 0.5f))/4096.0f/4096.0f;
    index += 2*incr;
    outputs->waveform_40 = floorf(4095*(raw_waveform_interp(osc, pos, index)/16 + 0.5f))/4096.0f + floorf(4095*(raw_waveform_interp(osc, pos, index+incr)/16 + 0.5f))/4096.0f/4096.0f;
    index += 2*incr;
    outputs->waveform_41 = floorf(4095*(raw_waveform_interp(osc, pos, index)/16 + 0.5f))/4096.0f + floorf(4095*(raw_waveform_interp(osc, pos, index+incr)/16 + 0.5f))/4096.0f/4096.0f;
    index += 2*incr;
    outputs->waveform_42 = floorf(4095*(raw_waveform_interp(osc, pos, index)/16 + 0.5f))/4096.0f + floorf(4095*(raw_waveform_interp(osc, pos, index+incr)/16 + 0.5f))/4096.0f/4096.0f;
    index += 2*incr;
    outputs->waveform_43 = floorf(4095*(raw_waveform_interp(osc, pos, index)/16 + 0.5f))/4096.0f + floorf(4095*(raw_waveform_interp(osc, pos, index+incr)/16 + 0.5f))/4096.0f/4096.0f;
    index += 2*incr;
    outputs->waveform_44 = floorf(4095*(raw_waveform_interp(osc, pos, index)/16 + 0.5f))/4096.0f + floorf(4095*(raw_waveform_interp(osc, pos, index+incr)/16 + 0.5f))/4096.0f/4096.0f;
    index += 2*incr;
    outputs->waveform_45 = floorf(4095*(raw_waveform_interp(osc, pos, index)/16 + 0.5f))/4096.0f + floorf(4095*(raw_waveform_interp(osc, pos, index+incr)/16 + 0.5f))/4096.0f/4096.0f;
    index += 2*incr;
    outputs->waveform_46 = floorf(4095*(raw_waveform_interp(osc, pos, index)/16 + 0.5f))/4096.0f + floorf(4095*(raw_waveform_interp(osc, pos, index+incr)/16 + 0.5f))/4096.0f/4096.0f;
    index += 2*incr;
    outputs->waveform_47 = floorf(4095*(raw_waveform_interp(osc, pos, index)/16 + 0.5f))/4096.0f + floorf(4095*(raw_waveform_interp(osc, pos, index+incr)/16 + 0.5f))/4096.0f/4096.0f;
    index += 2*incr;
    outputs->waveform_48 = floorf(4095*(raw_waveform_interp(osc, pos, index)/16 + 0.5f))/4096.0f + floorf(4095*(raw_waveform_interp(osc, pos, index+incr)/16 + 0.5f))/4096.0f/4096.0f;
    index += 2*incr;
    outputs->waveform_49 = floorf(4095*(raw_waveform_interp(osc, pos, index)/16 + 0.5f))/4096.0f + floorf(4095*(raw_waveform_interp(osc, pos, index+incr)/16 + 0.5f))/4096.0f/4096.0f;
    index += 2*incr;
    outputs->waveform_50 = floorf(4095*(raw_waveform_interp(osc, pos, index)/16 + 0.5f))/4096.0f + floorf(4095*(raw_waveform_interp(osc, pos, index+incr)/16 + 0.5f))/4096.0f/4096.0f;
    index += 2*incr;
    outputs->waveform_51 = floorf(4095*(raw_waveform_interp(osc, pos, index)/16 + 0.5f))/4096.0f + floorf(4095*(raw_waveform_interp(osc, pos, index+incr)/16 + 0.5f))/4096.0f/4096.0f;
    index += 2*incr;
    outputs->waveform_52 = floorf(4095*(raw_waveform_interp(osc, pos, index)/16 + 0.5f))/4096.0f + floorf(4095*(raw_waveform_interp(osc, pos, index+incr)/16 + 0.5f))/4096.0f/4096.0f;
    index += 2*incr;
    outputs->waveform_53 = floorf(4095*(raw_waveform_interp(osc, pos, index)/16 + 0.5f))/4096.0f + floorf(4095*(raw_waveform_interp(osc, pos, index+incr)/16 + 0.5f))/4096.0f/4096.0f;
    index += 2*incr;
    outputs->waveform_54 = floorf(4095*(raw_waveform_interp(osc, pos, index)/16 + 0.5f))/4096.0f + floorf(4095*(raw_waveform_interp(osc, pos, index+incr)/16 + 0.5f))/4096.0f/4096.0f;
    index += 2*incr;
    outputs->waveform_55 = floorf(4095*(raw_waveform_interp(osc, pos, index)/16 + 0.5f))/4096.0f + floorf(4095*(raw_waveform_interp(osc, pos, index+incr)/16 + 0.5f))/4096.0f/4096.0f;
    index += 2*incr;
    outputs->waveform_56 = floorf(4095*(raw_waveform_interp(osc, pos, index)/16 + 0.5f))/4096.0f + floorf(4095*(raw_waveform_interp(osc, pos, index+incr)/16 + 0.5f))/4096.0f/4096.0f;
}

void wavetables_t::display_current_processed_waveform(int voice, int osc) {
    if (current_processed_waveform[osc] == NULL) {
        return;
    }
    //TJBox_Float32 index = -0.5f;
    TJBox_Float32 index = 0.0;
    TJBox_Float32 incr = (MIN_TABLE_SIZE<<properties->table_size)/111.0f;
    outputs->waveform_1 = floorf(4095*(processed_waveform_interp(voice, osc, index)/16 + 0.5f))/4096.0f + floorf(4095*(processed_waveform_interp(voice, osc, index+incr)/16 + 0.5f))/4096.0f/4096.0f;
    index += 2*incr;
    outputs->waveform_2 = floorf(4095*(processed_waveform_interp(voice, osc, index)/16 + 0.5f))/4096.0f + floorf(4095*(processed_waveform_interp(voice, osc, index+incr)/16 + 0.5f))/4096.0f/4096.0f;
    index += 2*incr;
    outputs->waveform_3 = floorf(4095*(processed_waveform_interp(voice, osc, index)/16 + 0.5f))/4096.0f + floorf(4095*(processed_waveform_interp(voice, osc, index+incr)/16 + 0.5f))/4096.0f/4096.0f;
    index += 2*incr;
    outputs->waveform_4 = floorf(4095*(processed_waveform_interp(voice, osc, index)/16 + 0.5f))/4096.0f + floorf(4095*(processed_waveform_interp(voice, osc, index+incr)/16 + 0.5f))/4096.0f/4096.0f;
    index += 2*incr;
    outputs->waveform_5 = floorf(4095*(processed_waveform_interp(voice, osc, index)/16 + 0.5f))/4096.0f + floorf(4095*(processed_waveform_interp(voice, osc, index+incr)/16 + 0.5f))/4096.0f/4096.0f;
    index += 2*incr;
    outputs->waveform_6 = floorf(4095*(processed_waveform_interp(voice, osc, index)/16 + 0.5f))/4096.0f + floorf(4095*(processed_waveform_interp(voice, osc, index+incr)/16 + 0.5f))/4096.0f/4096.0f;
    index += 2*incr;
    outputs->waveform_7 = floorf(4095*(processed_waveform_interp(voice, osc, index)/16 + 0.5f))/4096.0f + floorf(4095*(processed_waveform_interp(voice, osc, index+incr)/16 + 0.5f))/4096.0f/4096.0f;
    index += 2*incr;
    outputs->waveform_8 = floorf(4095*(processed_waveform_interp(voice, osc, index)/16 + 0.5f))/4096.0f + floorf(4095*(processed_waveform_interp(voice, osc, index+incr)/16 + 0.5f))/4096.0f/4096.0f;
    index += 2*incr;
    outputs->waveform_9 = floorf(4095*(processed_waveform_interp(voice, osc, index)/16 + 0.5f))/4096.0f + floorf(4095*(processed_waveform_interp(voice, osc, index+incr)/16 + 0.5f))/4096.0f/4096.0f;
    index += 2*incr;
    outputs->waveform_10 = floorf(4095*(processed_waveform_interp(voice, osc, index)/16 + 0.5f))/4096.0f + floorf(4095*(processed_waveform_interp(voice, osc, index+incr)/16 + 0.5f))/4096.0f/4096.0f;
    index += 2*incr;
    outputs->waveform_11 = floorf(4095*(processed_waveform_interp(voice, osc, index)/16 + 0.5f))/4096.0f + floorf(4095*(processed_waveform_interp(voice, osc, index+incr)/16 + 0.5f))/4096.0f/4096.0f;
    index += 2*incr;
    outputs->waveform_12 = floorf(4095*(processed_waveform_interp(voice, osc, index)/16 + 0.5f))/4096.0f + floorf(4095*(processed_waveform_interp(voice, osc, index+incr)/16 + 0.5f))/4096.0f/4096.0f;
    index += 2*incr;
    outputs->waveform_13 = floorf(4095*(processed_waveform_interp(voice, osc, index)/16 + 0.5f))/4096.0f + floorf(4095*(processed_waveform_interp(voice, osc, index+incr)/16 + 0.5f))/4096.0f/4096.0f;
    index += 2*incr;
    outputs->waveform_14 = floorf(4095*(processed_waveform_interp(voice, osc, index)/16 + 0.5f))/4096.0f + floorf(4095*(processed_waveform_interp(voice, osc, index+incr)/16 + 0.5f))/4096.0f/4096.0f;
    index += 2*incr;
    outputs->waveform_15 = floorf(4095*(processed_waveform_interp(voice, osc, index)/16 + 0.5f))/4096.0f + floorf(4095*(processed_waveform_interp(voice, osc, index+incr)/16 + 0.5f))/4096.0f/4096.0f;
    index += 2*incr;
    outputs->waveform_16 = floorf(4095*(processed_waveform_interp(voice, osc, index)/16 + 0.5f))/4096.0f + floorf(4095*(processed_waveform_interp(voice, osc, index+incr)/16 + 0.5f))/4096.0f/4096.0f;
    index += 2*incr;
    outputs->waveform_17 = floorf(4095*(processed_waveform_interp(voice, osc, index)/16 + 0.5f))/4096.0f + floorf(4095*(processed_waveform_interp(voice, osc, index+incr)/16 + 0.5f))/4096.0f/4096.0f;
    index += 2*incr;
    outputs->waveform_18 = floorf(4095*(processed_waveform_interp(voice, osc, index)/16 + 0.5f))/4096.0f + floorf(4095*(processed_waveform_interp(voice, osc, index+incr)/16 + 0.5f))/4096.0f/4096.0f;
    index += 2*incr;
    outputs->waveform_19 = floorf(4095*(processed_waveform_interp(voice, osc, index)/16 + 0.5f))/4096.0f + floorf(4095*(processed_waveform_interp(voice, osc, index+incr)/16 + 0.5f))/4096.0f/4096.0f;
    index += 2*incr;
    outputs->waveform_20 = floorf(4095*(processed_waveform_interp(voice, osc, index)/16 + 0.5f))/4096.0f + floorf(4095*(processed_waveform_interp(voice, osc, index+incr)/16 + 0.5f))/4096.0f/4096.0f;
    index += 2*incr;
    outputs->waveform_21 = floorf(4095*(processed_waveform_interp(voice, osc, index)/16 + 0.5f))/4096.0f + floorf(4095*(processed_waveform_interp(voice, osc, index+incr)/16 + 0.5f))/4096.0f/4096.0f;
    index += 2*incr;
    outputs->waveform_22 = floorf(4095*(processed_waveform_interp(voice, osc, index)/16 + 0.5f))/4096.0f + floorf(4095*(processed_waveform_interp(voice, osc, index+incr)/16 + 0.5f))/4096.0f/4096.0f;
    index += 2*incr;
    outputs->waveform_23 = floorf(4095*(processed_waveform_interp(voice, osc, index)/16 + 0.5f))/4096.0f + floorf(4095*(processed_waveform_interp(voice, osc, index+incr)/16 + 0.5f))/4096.0f/4096.0f;
    index += 2*incr;
    outputs->waveform_24 = floorf(4095*(processed_waveform_interp(voice, osc, index)/16 + 0.5f))/4096.0f + floorf(4095*(processed_waveform_interp(voice, osc, index+incr)/16 + 0.5f))/4096.0f/4096.0f;
    index += 2*incr;
    outputs->waveform_25 = floorf(4095*(processed_waveform_interp(voice, osc, index)/16 + 0.5f))/4096.0f + floorf(4095*(processed_waveform_interp(voice, osc, index+incr)/16 + 0.5f))/4096.0f/4096.0f;
    index += 2*incr;
    outputs->waveform_26 = floorf(4095*(processed_waveform_interp(voice, osc, index)/16 + 0.5f))/4096.0f + floorf(4095*(processed_waveform_interp(voice, osc, index+incr)/16 + 0.5f))/4096.0f/4096.0f;
    index += 2*incr;
    outputs->waveform_27 = floorf(4095*(processed_waveform_interp(voice, osc, index)/16 + 0.5f))/4096.0f + floorf(4095*(processed_waveform_interp(voice, osc, index+incr)/16 + 0.5f))/4096.0f/4096.0f;
    index += 2*incr;
    outputs->waveform_28 = floorf(4095*(processed_waveform_interp(voice, osc, index)/16 + 0.5f))/4096.0f + floorf(4095*(processed_waveform_interp(voice, osc, index+incr)/16 + 0.5f))/4096.0f/4096.0f;
    index += 2*incr;
    outputs->waveform_29 = floorf(4095*(processed_waveform_interp(voice, osc, index)/16 + 0.5f))/4096.0f + floorf(4095*(processed_waveform_interp(voice, osc, index+incr)/16 + 0.5f))/4096.0f/4096.0f;
    index += 2*incr;
    outputs->waveform_30 = floorf(4095*(processed_waveform_interp(voice, osc, index)/16 + 0.5f))/4096.0f + floorf(4095*(processed_waveform_interp(voice, osc, index+incr)/16 + 0.5f))/4096.0f/4096.0f;
    index += 2*incr;
    outputs->waveform_31 = floorf(4095*(processed_waveform_interp(voice, osc, index)/16 + 0.5f))/4096.0f + floorf(4095*(processed_waveform_interp(voice, osc, index+incr)/16 + 0.5f))/4096.0f/4096.0f;
    index += 2*incr;
    outputs->waveform_32 = floorf(4095*(processed_waveform_interp(voice, osc, index)/16 + 0.5f))/4096.0f + floorf(4095*(processed_waveform_interp(voice, osc, index+incr)/16 + 0.5f))/4096.0f/4096.0f;
    index += 2*incr;
    outputs->waveform_33 = floorf(4095*(processed_waveform_interp(voice, osc, index)/16 + 0.5f))/4096.0f + floorf(4095*(processed_waveform_interp(voice, osc, index+incr)/16 + 0.5f))/4096.0f/4096.0f;
    index += 2*incr;
    outputs->waveform_34 = floorf(4095*(processed_waveform_interp(voice, osc, index)/16 + 0.5f))/4096.0f + floorf(4095*(processed_waveform_interp(voice, osc, index+incr)/16 + 0.5f))/4096.0f/4096.0f;
    index += 2*incr;
    outputs->waveform_35 = floorf(4095*(processed_waveform_interp(voice, osc, index)/16 + 0.5f))/4096.0f + floorf(4095*(processed_waveform_interp(voice, osc, index+incr)/16 + 0.5f))/4096.0f/4096.0f;
    index += 2*incr;
    outputs->waveform_36 = floorf(4095*(processed_waveform_interp(voice, osc, index)/16 + 0.5f))/4096.0f + floorf(4095*(processed_waveform_interp(voice, osc, index+incr)/16 + 0.5f))/4096.0f/4096.0f;
    index += 2*incr;
    outputs->waveform_37 = floorf(4095*(processed_waveform_interp(voice, osc, index)/16 + 0.5f))/4096.0f + floorf(4095*(processed_waveform_interp(voice, osc, index+incr)/16 + 0.5f))/4096.0f/4096.0f;
    index += 2*incr;
    outputs->waveform_38 = floorf(4095*(processed_waveform_interp(voice, osc, index)/16 + 0.5f))/4096.0f + floorf(4095*(processed_waveform_interp(voice, osc, index+incr)/16 + 0.5f))/4096.0f/4096.0f;
    index += 2*incr;
    outputs->waveform_39 = floorf(4095*(processed_waveform_interp(voice, osc, index)/16 + 0.5f))/4096.0f + floorf(4095*(processed_waveform_interp(voice, osc, index+incr)/16 + 0.5f))/4096.0f/4096.0f;
    index += 2*incr;
    outputs->waveform_40 = floorf(4095*(processed_waveform_interp(voice, osc, index)/16 + 0.5f))/4096.0f + floorf(4095*(processed_waveform_interp(voice, osc, index+incr)/16 + 0.5f))/4096.0f/4096.0f;
    index += 2*incr;
    outputs->waveform_41 = floorf(4095*(processed_waveform_interp(voice, osc, index)/16 + 0.5f))/4096.0f + floorf(4095*(processed_waveform_interp(voice, osc, index+incr)/16 + 0.5f))/4096.0f/4096.0f;
    index += 2*incr;
    outputs->waveform_42 = floorf(4095*(processed_waveform_interp(voice, osc, index)/16 + 0.5f))/4096.0f + floorf(4095*(processed_waveform_interp(voice, osc, index+incr)/16 + 0.5f))/4096.0f/4096.0f;
    index += 2*incr;
    outputs->waveform_43 = floorf(4095*(processed_waveform_interp(voice, osc, index)/16 + 0.5f))/4096.0f + floorf(4095*(processed_waveform_interp(voice, osc, index+incr)/16 + 0.5f))/4096.0f/4096.0f;
    index += 2*incr;
    outputs->waveform_44 = floorf(4095*(processed_waveform_interp(voice, osc, index)/16 + 0.5f))/4096.0f + floorf(4095*(processed_waveform_interp(voice, osc, index+incr)/16 + 0.5f))/4096.0f/4096.0f;
    index += 2*incr;
    outputs->waveform_45 = floorf(4095*(processed_waveform_interp(voice, osc, index)/16 + 0.5f))/4096.0f + floorf(4095*(processed_waveform_interp(voice, osc, index+incr)/16 + 0.5f))/4096.0f/4096.0f;
    index += 2*incr;
    outputs->waveform_46 = floorf(4095*(processed_waveform_interp(voice, osc, index)/16 + 0.5f))/4096.0f + floorf(4095*(processed_waveform_interp(voice, osc, index+incr)/16 + 0.5f))/4096.0f/4096.0f;
    index += 2*incr;
    outputs->waveform_47 = floorf(4095*(processed_waveform_interp(voice, osc, index)/16 + 0.5f))/4096.0f + floorf(4095*(processed_waveform_interp(voice, osc, index+incr)/16 + 0.5f))/4096.0f/4096.0f;
    index += 2*incr;
    outputs->waveform_48 = floorf(4095*(processed_waveform_interp(voice, osc, index)/16 + 0.5f))/4096.0f + floorf(4095*(processed_waveform_interp(voice, osc, index+incr)/16 + 0.5f))/4096.0f/4096.0f;
    index += 2*incr;
    outputs->waveform_49 = floorf(4095*(processed_waveform_interp(voice, osc, index)/16 + 0.5f))/4096.0f + floorf(4095*(processed_waveform_interp(voice, osc, index+incr)/16 + 0.5f))/4096.0f/4096.0f;
    index += 2*incr;
    outputs->waveform_50 = floorf(4095*(processed_waveform_interp(voice, osc, index)/16 + 0.5f))/4096.0f + floorf(4095*(processed_waveform_interp(voice, osc, index+incr)/16 + 0.5f))/4096.0f/4096.0f;
    index += 2*incr;
    outputs->waveform_51 = floorf(4095*(processed_waveform_interp(voice, osc, index)/16 + 0.5f))/4096.0f + floorf(4095*(processed_waveform_interp(voice, osc, index+incr)/16 + 0.5f))/4096.0f/4096.0f;
    index += 2*incr;
    outputs->waveform_52 = floorf(4095*(processed_waveform_interp(voice, osc, index)/16 + 0.5f))/4096.0f + floorf(4095*(processed_waveform_interp(voice, osc, index+incr)/16 + 0.5f))/4096.0f/4096.0f;
    index += 2*incr;
    outputs->waveform_53 = floorf(4095*(processed_waveform_interp(voice, osc, index)/16 + 0.5f))/4096.0f + floorf(4095*(processed_waveform_interp(voice, osc, index+incr)/16 + 0.5f))/4096.0f/4096.0f;
    index += 2*incr;
    outputs->waveform_54 = floorf(4095*(processed_waveform_interp(voice, osc, index)/16 + 0.5f))/4096.0f + floorf(4095*(processed_waveform_interp(voice, osc, index+incr)/16 + 0.5f))/4096.0f/4096.0f;
    index += 2*incr;
    outputs->waveform_55 = floorf(4095*(processed_waveform_interp(voice, osc, index)/16 + 0.5f))/4096.0f + floorf(4095*(processed_waveform_interp(voice, osc, index+incr)/16 + 0.5f))/4096.0f/4096.0f;
    index += 2*incr;
    outputs->waveform_56 = floorf(4095*(processed_waveform_interp(voice, osc, index)/16 + 0.5f))/4096.0f + floorf(4095*(processed_waveform_interp(voice, osc, index+incr)/16 + 0.5f))/4096.0f/4096.0f;
}
*/