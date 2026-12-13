// Windowed macOS host for the same translated code, for testing without a phone.

#include <rex/app/title_app.h>

#include "generated/default/codmw3_init.h"
#include "renderer_options.h"

class Codmw3App : public rex::app::TitleApp {
 public:
  Codmw3App() : TitleApp("codmw3", kPPCImageConfig) {
    // CODMW3_BACKGROUND_SHADERS=1 or 0 stands for the switch in the iOS app's settings.
    const char* background = std::getenv("CODMW3_BACKGROUND_SHADERS");
    codmw3::ConfigureShaders(background ? *background == '1' : codmw3::kBackgroundByDefault);
  }
};

REX_TITLE_APP(Codmw3App)
