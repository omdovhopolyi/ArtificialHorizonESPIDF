#include <cstdio>
#include <LovyanGFX.h>
#include <esp_littlefs.h>
#include "esp_log.h"
#include "esp_err.h"

struct Config
{
    static constexpr unsigned long UpdateInterval = 100L;

    static constexpr uint8_t PinRX = 18;
    static constexpr uint8_t PinTX = 17;
    static constexpr unsigned long UARTBaud = 115200;

    static constexpr uint8_t PinSDA = 8;
    static constexpr uint8_t PinSCL = 9;

    static constexpr uint16_t PixPer10Degrees = 24;
    inline static constexpr float PitchMax = 60.f;
    static constexpr float SpriteBackScale = 1.5f;
    
    static constexpr uint8_t PinSCLK = 12;
    static constexpr uint8_t PinMOSI = 11;
    static constexpr uint8_t PinDC = 6;

    static constexpr uint8_t PinCS = 10;
    static constexpr uint8_t PinRST = 7;

    static constexpr uint16_t ScreenWidth = 128;
    static constexpr uint16_t ScreenHeight = 128;
    static constexpr uint8_t ScreenColorDepth = 16;
    static constexpr uint8_t ScreenOrientation = 0;

    static constexpr uint16_t BackgroundSpriteWidth = 196;
    static constexpr uint16_t BackgroundSpriteHeight = 197;
    static constexpr uint8_t BackgroundSpriteColorDepth = 16;
    static constexpr uint8_t TargetSpriteColorDepth = 16;

    static constexpr uint8_t MPU9250Address = 0x68;
    static constexpr uint8_t FilterIterations = 15;

    static constexpr uint32_t TimerFrequency = 1000000;
    static constexpr uint32_t TimerAlarmPeriod = 33333;
};


class LGFX : public lgfx::LGFX_Device
{
public:
    LGFX();

private:
    lgfx::Panel_ST7735S _panel;
    lgfx::Bus_SPI _bus;
};

LGFX::LGFX()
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

inline uint8_t* loadImage(
    const char* path,
    size_t& imageSize)
{
    FILE* file = fopen(path, "rb");

    if (!file)
    {
        ESP_LOGE("ImageLoader", "Cannot open %s", path);
        return nullptr;
    }

    fseek(file, 0, SEEK_END);
    imageSize = ftell(file);
    rewind(file);

    uint8_t* buffer =
        static_cast<uint8_t*>(malloc(imageSize));

    if (!buffer)
    {
        ESP_LOGE("ImageLoader", "Memory allocation failed");
        fclose(file);
        return nullptr;
    }

    const size_t bytesRead =
        fread(buffer, 1, imageSize, file);

    fclose(file);

    if (bytesRead != imageSize)
    {
        free(buffer);
        return nullptr;
    }

    ESP_LOGI(
        "ImageLoader",
        "Loaded %u bytes",
        static_cast<unsigned>(imageSize)
    );

    return buffer;
}

extern "C" void app_main(void)
{
    esp_vfs_littlefs_conf_t conf = {};

    conf.base_path = "/littlefs";
    conf.partition_label = "littlefs";
    conf.format_if_mount_failed = false;

    ESP_ERROR_CHECK(
        esp_vfs_littlefs_register(&conf)
    );

    size_t total = 0;
    size_t used = 0;

    ESP_ERROR_CHECK(
        esp_littlefs_info("littlefs", &total, &used)
    );

    ESP_LOGI(
        "LittleFS",
        "Total: %u, Used: %u",
        static_cast<unsigned>(total),
        static_cast<unsigned>(used)
    );

    static LGFX lcd;
    static LGFX_Sprite background(&lcd);

    // Initialize display
    lcd.init();
    lcd.setRotation(0);
    lcd.setColorDepth(16);
    lcd.fillScreen(TFT_BLACK);

    // Initialize filesystem
    //storage::init();

    // Load PNG
    size_t pngSize = 0;

    uint8_t* pngData = loadImage(
        "/littlefs/ah_back_20.png",
        pngSize
    );

    if (!pngData)
    {
        ESP_LOGE("Main", "PNG loading failed");
        return;
    }

    // Create sprite
    background.setColorDepth(16);
    background.setPsram(true);

    if (!background.createSprite(196, 197))
    {
        ESP_LOGE("Main", "Sprite allocation failed");
        free(pngData);
        return;
    }

    // Draw PNG into sprite
    background.fillSprite(TFT_BLACK);

    if (!background.drawPng(pngData, pngSize, 0, 0))
    {
        ESP_LOGE("Main", "PNG decoding failed");
        free(pngData);
        return;
    }

    free(pngData);

    // Display sprite
    background.pushSprite(-34, -34);

    while (true)
    {
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}
