// Windowed macOS host for the same translated code, for testing without a phone.

#include <rex/app/title_app.h>

#include "generated/default/codmw3_init.h"

class Codmw3App : public rex::app::TitleApp {
 public:
  Codmw3App() : TitleApp("codmw3", kPPCImageConfig) {}
};

REX_TITLE_APP(Codmw3App)
