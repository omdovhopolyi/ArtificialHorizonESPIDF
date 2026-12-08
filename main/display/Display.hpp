#ifndef DISPLAY_H
#define DISPLAY_H

#include "common/Component.hpp"
#include "display/LGFXDevice.hpp"

namespace ah
{
    class Display final
        : public Component
    {
    public:
        Display();
        void Init() override;
        void HandleTelemetry(TelemetryData& data) override;

    private:
        void InitLCD();
        void CreateBackgroundSprite();
        void CreateTargetSprite();
        void CreateBufferSprite();

        static uint8_t* LoadImage(const char* path, size_t& imageSize);

    private:
        LGFXDevice _lcd;
        LGFX_Sprite _background;
        LGFX_Sprite _targetSprite;
        LGFX_Sprite _bufferSprite;
    };
}

#endif
