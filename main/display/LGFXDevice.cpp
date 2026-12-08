#include "display/LGFXDevice.hpp"
#include "common/Config.hpp"

namespace ah
{
    LGFXDevice::LGFXDevice()
    {
        auto busConfig = _bus.config();
        busConfig.freq_write = Config::Display_BusFreqWrite;
        busConfig.pin_sclk = Config::Display_PinSCLK;
        busConfig.pin_mosi = Config::Display_PinMOSI;
        busConfig.pin_dc = Config::Display_PinDC;

        _bus.config(busConfig);
        _panel.setBus(&_bus);

        auto panelConfig = _panel.config();
        panelConfig.pin_cs = Config::Display_PinCS;
        panelConfig.pin_rst = Config::Display_PinRST;
        panelConfig.panel_width = Config::Display_ScreenWidth;
        panelConfig.panel_height = Config::Display_ScreenHeight;

        _panel.config(panelConfig);
        setPanel(&_panel);
    }
}
