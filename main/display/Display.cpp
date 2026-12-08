#include "display/Display.hpp"
#include "esp_log.h"
#include "common/Config.hpp"
#include "common/TelemetryData.hpp"

namespace ah
{
    Display::Display()
        : _background(&_lcd)
        , _targetSprite(&_lcd)
        , _bufferSprite(&_lcd)
    {}

    void Display::Init()
    {
        InitLCD();
        CreateBackgroundSprite();
        CreateTargetSprite();
        CreateBufferSprite();
    }

    void Display::HandleTelemetry(TelemetryData& data)
    {
        _lcd.startWrite();
        float correctedPitch = data.pitch / 10.f * Config::PixPer10Degrees;
        correctedPitch = std::max(std::min(correctedPitch, Config::PitchMax), -Config::PitchMax);
        _bufferSprite.fillScreen(data.pitch < 0.f ? 0x061F : 0xD321);
        _background.setPivot(_background.getPivotX(), _background.height() / 2 + correctedPitch);
        _background.pushRotateZoom(&_bufferSprite, Config::ScreenWidth / 2, Config::ScreenHeight / 2, data.roll, Config::SpriteBackScale, Config::SpriteBackScale);
        _targetSprite.pushSprite(&_bufferSprite, 0, 0, TFT_BLACK);
        _bufferSprite.pushSprite(0, 0);
        _lcd.endWrite();
    }

    void Display::InitLCD()
    {
        _lcd.init();
        _lcd.setRotation(0);
        _lcd.setColorDepth(Config::ScreenColorDepth);
        _lcd.fillScreen(TFT_BLACK);
    }

    void Display::CreateBackgroundSprite()
    {
        size_t imageSize = 0U;

        uint8_t* backgroundPngData = LoadImage("/littlefs/ah_back_20.png", imageSize);

        if (!backgroundPngData) {
            ESP_LOGE(TAG, "PNG loading failed");
            return;
        }

        _background.setColorDepth(Config::BackgroundSpriteColorDepth);
        _background.setPsram(true);

        if (!_background.createSprite(ah::Config::BackgroundSpriteWidth, ah::Config::BackgroundSpriteHeight)) {
            ESP_LOGE(TAG, "Sprite allocation failed");
            free(backgroundPngData);
            return;
        }

        _background.fillSprite(TFT_BLACK);

        if (!_background.drawPng(backgroundPngData, imageSize, 0, 0)) {
            ESP_LOGE("Main", "PNG decoding failed");
            free(backgroundPngData);
            return;
        }

        free(backgroundPngData);

        _background.setPivot(_background.width() / 2, _background.height() / 2);
    }

    void Display::CreateTargetSprite()
    {
        size_t imageSize = 0U;
        uint8_t* targetPngData = LoadImage("/littlefs/ah_target.png", imageSize);

        if (!targetPngData) {
            ESP_LOGE("Main", "PNG loading failed");
            return;
        }

        _targetSprite.setColorDepth(Config::TargetSpriteColorDepth);
        _targetSprite.setPsram(true);

        if (!_targetSprite.createSprite(ah::Config::ScreenWidth, ah::Config::ScreenWidth)) {
            ESP_LOGE("Main", "Sprite allocation failed");
            free(targetPngData);
            return;
        }

        _targetSprite.fillSprite(TFT_BLACK);

        if (!_targetSprite.drawPng(targetPngData, imageSize, 0, 0)) {
            ESP_LOGE("Main", "PNG decoding failed");
            free(targetPngData);
            return;
        }

        free(targetPngData);
    }

    void Display::CreateBufferSprite()
    {
        const bool isCreated = _bufferSprite.createSprite(ah::Config::ScreenWidth, ah::Config::ScreenWidth);

        if (!isCreated) {
            ESP_LOGE("Main", "Sprite allocation failed");
        }
    }

    uint8_t* Display::LoadImage(const char* path, size_t& imageSize)
    {
        FILE* file = fopen(path, "rb");

        if (!file) {
            ESP_LOGE("ImageLoader", "Cannot open %s", path);
            return nullptr;
        }

        fseek(file, 0, SEEK_END);
        imageSize = ftell(file);
        rewind(file);

        uint8_t* buffer = static_cast<uint8_t*>(malloc(imageSize));

        if (!buffer) {
            ESP_LOGE("ImageLoader", "Memory allocation failed");
            fclose(file);
            return nullptr;
        }

        const size_t bytesRead = fread(buffer, 1, imageSize, file);

        fclose(file);

        if (bytesRead != imageSize) {
            free(buffer);
            return nullptr;
        }

        ESP_LOGI("ImageLoader", "Loaded %u bytes", static_cast<unsigned>(imageSize));

        return buffer;
    }
}
