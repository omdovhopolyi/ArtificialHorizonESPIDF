#include "display/LGFXDevice.hpp"
#include "common/Config.hpp"

namespace ah
{
    LGFXDevice::LGFXDevice()
    {
        auto bus_cfg = _bus.config();

        bus_cfg.freq_write = 27000000;

        bus_cfg.pin_sclk = Config::PinSCLK;
        bus_cfg.pin_mosi = Config::PinMOSI;
        bus_cfg.pin_dc = Config::PinDC;

        _bus.config(bus_cfg);
        _panel.setBus(&_bus);

        auto panel_cfg = _panel.config();

        panel_cfg.pin_cs = Config::PinCS;
        panel_cfg.pin_rst = Config::PinRST;

        panel_cfg.panel_width = Config::ScreenWidth;
        panel_cfg.panel_height = Config::ScreenHeight;

        _panel.config(panel_cfg);
        setPanel(&_panel);
    }
}
