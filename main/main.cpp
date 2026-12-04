#include "app/App.hpp"

extern "C" void app_main(void) {
  static App app;
  app.run();
}
