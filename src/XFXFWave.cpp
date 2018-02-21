#include "XFXWave.hpp"

// The plugin-wide instance of the Plugin class
Plugin *plugin;

void init(rack::Plugin *p) {
	plugin = p;
	// The "slug" is the unique identifier for your plugin and must never change after release, so choose wisely.
	// It must only contain letters, numbers, and characters "-" and "_". No spaces.
	// To guarantee uniqueness, it is a good idea to prefix the slug by your name, alias, or company name if available, e.g. "MyCompany-MyPlugin".
	// The ZIP package must only contain one folder, with the name equal to the plugin's slug.
	p->slug = "Blamsoft-XFXWave";
#ifdef VERSION
	p->version = TOSTRING(VERSION);
#endif
	p->website = "http://blamsoft.com/vcv-rack/xfx-wave/";
	p->manual = "http://blamsoft.com/wp-content/uploads/2018/02/XFXWaveUserManual.pdf";

	// Add all Models defined throughout the plugin
	p->addModel(modelXFXWaveModule);

	// Any other plugin initialization may go here.
	// As an alternative, consider lazy-loading assets and lookup tables when your module is created to reduce startup times of Rack.
}
