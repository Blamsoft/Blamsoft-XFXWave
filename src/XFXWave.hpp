#include "rack.hpp"

using namespace rack;

extern Plugin *plugin;

////////////////////
// module widgets
////////////////////

struct XFXWaveModuleWidget : ModuleWidget {
	XFXWaveModuleWidget();
	Menu *createContextMenu() override;
};
