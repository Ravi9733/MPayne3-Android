// Windowed macOS host for the same translated code, for testing without a phone.

#include <rex/app/title_app.h>

#include "generated/default/maxpayne3_init.h"
#include "renderer_options.h"

void StartInputScript();  // input_script.cpp

class Maxpayne3App : public rex::app::TitleApp {
 public:
  Maxpayne3App() : TitleApp("maxpayne3", kPPCImageConfig) {
    maxpayne3::PreferSynchronousShaderCompilation();
  }

 protected:
  rex::Result<void> OnTitleLaunch(rex::kernel::TitleRuntime& title) override {
    StartInputScript();
    return TitleApp::OnTitleLaunch(title);
  }
};

REX_TITLE_APP(Maxpayne3App)
