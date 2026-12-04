#include "display/LGFXCustom.hpp"

#include "display/DisplayConfig.hpp"

LGFXCustom::LGFXCustom() {
  configureBus();
  configurePanel();
  setPanel(&panel_);
}

void LGFXCustom::configureBus() {
  auto busConfig = bus_.config();
  busConfig.spi_host = SPI2_HOST;
  busConfig.spi_mode = 0;
  busConfig.freq_write = 40000000;  // Stable sweet spot (27MHz). Drop to 16000000 if wires are long.
  busConfig.freq_read = 16000000;
  busConfig.spi_3wire = false;
  busConfig.use_lock = true;  // CRITICAL for thread/LVGL safety
  busConfig.dma_channel = SPI_DMA_CH_AUTO;

  busConfig.pin_sclk = DisplayConfig::kPinClk;
  busConfig.pin_mosi = DisplayConfig::kPinMosi;
  busConfig.pin_miso = DisplayConfig::kPinMiso;
  busConfig.pin_dc = DisplayConfig::kPinDc;
  bus_.config(busConfig);
  panel_.setBus(&bus_);
}

void LGFXCustom::configurePanel() {
  auto panelSettings = panel_.config();
  panelSettings.pin_cs = DisplayConfig::kPinCs;
  panelSettings.pin_rst = DisplayConfig::kPinRst;
  // panelSettings.pin_bl = DisplayConfig::kPinBacklight;
  panelSettings.panel_width = DisplayConfig::kWidth;
  panelSettings.panel_height = DisplayConfig::kHeight;
  panelSettings.offset_x = -80;
  panelSettings.offset_y = 0;
  panelSettings.dummy_read_pixel = 8;
  panelSettings.dummy_read_bits = 1;
  panelSettings.readable = false;
  panelSettings.invert = false;
  panelSettings.rgb_order = true;
  panelSettings.offset_rotation = 6;
  panelSettings.dlen_16bit = false;
  panelSettings.bus_shared = false;  // Set to true ONLY if sharing SPI pins with an SD card
  panel_.config(panelSettings);
}
