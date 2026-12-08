#ifndef LGFXDEVICE_H
#define LGFXDEVICE_H

#include <LovyanGFX.h>

namespace ah
{
    class LGFXDevice : public lgfx::LGFX_Device
    {
    public:
        LGFXDevice();

    private:
        lgfx::Panel_ST7735S _panel;
        lgfx::Bus_SPI _bus;
    };
}

#endif
