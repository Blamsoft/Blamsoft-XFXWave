typedef TJBox_Float32 float4x32 __attribute__((__vector_size__(16)));
typedef TJBox_Int32 int4x32 __attribute__((__vector_size__(16)));
typedef TJBox_UInt32 uint4x32 __attribute__((__vector_size__(16)));

#if (!defined(BLAM_SIMD))
#define BLAM_SIMD 1
const float4x32 zeros = {0.0, 0.0, 0.0, 0.0};
const float4x32 ones = {1.0, 1.0, 1.0, 1.0};
const float4x32 halfs = {0.5, 0.5, 0.5, 0.5};
const float4x32 sixtyfours = {64.0, 64.0, 64.0, 64.0};

#if (!defined(__builtin_convertvector))
#define __builtin_convertvector(value, type) convert_to_##type(value)

inline float4x32 convert_to_float4x32(int4x32 value) {
	float4x32 res = {(float)value[0], (float)value[1], (float)value[2], (float)value[3]};
	return res;
}

inline float4x32 convert_to_float4x32(uint4x32 value) {
	float4x32 res = {(float)value[0], (float)value[1], (float)value[2], (float)value[3]};
	return res;
}

inline int4x32 convert_to_int4x32(float4x32 value) {
	int4x32 res = {(int)value[0], (int)value[1], (int)value[2], (int)value[3]};
	return res;
}

inline int4x32 convert_to_int4x32(uint4x32 value) {
	int4x32 res = {(int)value[0], (int)value[1], (int)value[2], (int)value[3]};
	return res;
}

inline uint4x32 convert_to_uint4x32(float4x32 value) {
	uint4x32 res = {(unsigned int)value[0], (unsigned int)value[1], (unsigned int)value[2], (unsigned int)value[3]};
	return res;
}

inline uint4x32 convert_to_uint4x32(int4x32 value) {
	uint4x32 res = {(unsigned int)value[0], (unsigned int)value[1], (unsigned int)value[2], (unsigned int)value[3]};
	return res;
}
#endif

#endif
