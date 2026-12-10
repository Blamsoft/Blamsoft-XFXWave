# Blamsoft-XFXWave
Blamsoft XFX Wave

## Building

This is a [VCV Rack](https://vcvrack.com) plugin. It is built with the Rack plugin Makefile framework: set `RACK_DIR` to the Rack SDK (it defaults to `../..`, i.e. this folder is placed two levels below the Rack SDK, such as in `plugins/`) and run `make`. `make dist` packages the plugin.

## License

Released under the [MIT License](LICENSE). Copyright (c) 2018-2026 Blamsoft, Inc.

## Third-party code

- **KissFFT** (`src/kiss_fft.*`, `src/kiss_fftr.*`, `src/_kiss_fft_guts.h`) - Copyright (c) 2003-2010 Mark Borgerding, BSD 3-clause license (notice retained in the source files).
- **dr_wav** (`src/dr_wav.h`) - by David Reid, public domain / unlicense (statement retained at the end of the file).
- **Segment14 font** (`res/Segment14.ttf`) - Copyright (c) 2009 Paul Flo Williams, SIL Open Font License 1.1 (license text is embedded in the font file).

These components keep their own licenses.

