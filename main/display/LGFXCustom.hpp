#pragma once

#include <LovyanGFX.hpp>
#include "lgfx/v1/panel/Panel_ILI9341.hpp"

class LGFXCustom : public lgfx::LGFX_Device {
 public:
  LGFXCustom();

  LGFXCustom(const LGFXCustom&) = delete;
  LGFXCustom& operator=(const LGFXCustom&) = delete;

 private:
  void configureBus();
  void configurePanel();

  lgfx::Panel_ILI9341 panel_;
  lgfx::Bus_SPI bus_;
};
