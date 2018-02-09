#define PI 3.14159265358979323846f

class complex_t {
private:
public:
	// data
	TJBox_Float32 mag;
	TJBox_Float32 arg;
	TJBox_Float32 a;
	TJBox_Float32 b;
	// functions
	complex_t(void) {
		mag = 0.0;
		arg = 0.0;
        a = 0.0;
        b = 0.0;
	}
	inline void calc_polar(void) {
		mag = sqrtf(a*a + b*b);
        if (a == 0.0) {
            if (b == 0.0) {
                arg = 0.0;
            }
            else if (b > 0.0) {
                arg = 0.25f;
            }
            else {
                arg = 0.75f;
            }
        }
        else {
            arg = atanf(b/a)/(2*PI);
            if (a < 0.0) {
                arg -= 0.5f;
            }
        }
	}
    inline void calc_cartesian(void) {
        a = mag*cos(2*PI*arg);
        b = mag*sin(2*PI*arg);
    }
};
