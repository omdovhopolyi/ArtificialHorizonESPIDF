#include <cstdio>
#include <LovyanGFX.h>
#include <esp_littlefs.h>
#include "esp_timer.h"
#include "driver/uart.h"
#include "driver/i2c_master.h"
#include "driver/gptimer.h"
#include "esp_log.h"
#include "esp_err.h"
#include "madgwick_filter.hpp"

static const char *TAG = "example";

#define I2C_MASTER_SCL_IO           GPIO_NUM_9       /*!< GPIO number used for I2C master clock */
#define I2C_MASTER_SDA_IO           GPIO_NUM_8       /*!< GPIO number used for I2C master data  */
#define I2C_MASTER_NUM              I2C_NUM_0                   /*!< I2C port number for master dev */
#define I2C_MASTER_FREQ_HZ          100000                      /*!< I2C master clock frequency */
#define I2C_MASTER_TX_BUF_DISABLE   0                           /*!< I2C master doesn't need buffer */
#define I2C_MASTER_RX_BUF_DISABLE   0                           /*!< I2C master doesn't need buffer */
#define I2C_MASTER_TIMEOUT_MS       1000

#define MPU9250_SENSOR_ADDR         0x68        /*!< Address of the MPU9250 sensor */
#define MPU9250_WHO_AM_I_REG_ADDR   0x75        /*!< Register addresses of the "who am I" register */
#define MPU9250_PWR_MGMT_1_REG_ADDR 0x6B        /*!< Register addresses of the power management register */
#define MPU9250_RESET_BIT           7


// Identity
constexpr uint8_t WHO_AM_I = 0x75;

// Power management
constexpr uint8_t PWR_MGMT_1 = 0x6B;
constexpr uint8_t PWR_MGMT_2 = 0x6C;

// Configuration
constexpr uint8_t CONFIG = 0x1A;
constexpr uint8_t SMPLRT_DIV = 0x19;
constexpr uint8_t GYRO_CONFIG = 0x1B;
constexpr uint8_t ACCEL_CONFIG = 0x1C;
constexpr uint8_t ACCEL_CONFIG2 = 0x1D;

// Accelerometer measurements
constexpr uint8_t ACCEL_XOUT_H = 0x3B;
constexpr uint8_t ACCEL_XOUT_L = 0x3C;
constexpr uint8_t ACCEL_YOUT_H = 0x3D;
constexpr uint8_t ACCEL_YOUT_L = 0x3E;
constexpr uint8_t ACCEL_ZOUT_H = 0x3F;
constexpr uint8_t ACCEL_ZOUT_L = 0x40;

// Gyroscope measurements
constexpr uint8_t GYRO_XOUT_H = 0x43;
constexpr uint8_t GYRO_XOUT_L = 0x44;
constexpr uint8_t GYRO_YOUT_H = 0x45;
constexpr uint8_t GYRO_YOUT_L = 0x46;
constexpr uint8_t GYRO_ZOUT_H = 0x47;
constexpr uint8_t GYRO_ZOUT_L = 0x48;

constexpr uart_port_t UART_PORT = UART_NUM_1;
constexpr unsigned long UART_BAUD_RATE = 115200;
constexpr uint8_t UART_TX_PIN = GPIO_NUM_17;
constexpr uint8_t UART_RX_PIN = GPIO_NUM_18;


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
    static constexpr float SpriteBackScale = 1.3f;
    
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



/**
 * @brief Read a sequence of bytes from a MPU9250 sensor registers
 */
static esp_err_t mpu9250_register_read(i2c_master_dev_handle_t dev_handle, uint8_t reg_addr, uint8_t *data, size_t len)
{
    return i2c_master_transmit_receive(dev_handle, &reg_addr, 1, data, len, I2C_MASTER_TIMEOUT_MS);
}

/**
 * @brief Write a byte to a MPU9250 sensor register
 */
static esp_err_t mpu9250_register_write_byte(i2c_master_dev_handle_t dev_handle, uint8_t reg_addr, uint8_t data)
{
    uint8_t write_buf[2] = {reg_addr, data};
    return i2c_master_transmit(dev_handle, write_buf, sizeof(write_buf), I2C_MASTER_TIMEOUT_MS);
}

/**
 * @brief i2c master initialization
 */
static void i2c_master_init(i2c_master_bus_handle_t *bus_handle, i2c_master_dev_handle_t *dev_handle)
{
    i2c_master_bus_config_t bus_config = {};
    bus_config.i2c_port = I2C_MASTER_NUM;
    bus_config.sda_io_num = I2C_MASTER_SDA_IO;
    bus_config.scl_io_num = I2C_MASTER_SCL_IO;
    bus_config.clk_source = I2C_CLK_SRC_DEFAULT;
    bus_config.glitch_ignore_cnt = 7;
    bus_config.flags.enable_internal_pullup = true;
    ESP_ERROR_CHECK(i2c_new_master_bus(&bus_config, bus_handle));

    i2c_device_config_t dev_config = {};
    dev_config.dev_addr_length = I2C_ADDR_BIT_LEN_7;
    dev_config.device_address = MPU9250_SENSOR_ADDR;
    dev_config.scl_speed_hz = I2C_MASTER_FREQ_HZ;
    ESP_ERROR_CHECK(i2c_master_bus_add_device(*bus_handle, &dev_config, dev_handle));
}

struct TelemetryData
{
    float pitch = 0.f;
    float roll = 0.f;
    uint32_t timestamp = 0UL;
};

static constexpr uint16_t Header = 0xAA55;

enum class Command : uint8_t
{
    Point = 0x01,
    Reset = 0x02
};

uint8_t uartBuffer[15];

void SerializeInt8(uint8_t value, uint8_t& index)
{
    uartBuffer[index++] = value;
}

void SerializeInt16(uint16_t value, uint8_t& index)
{
    uartBuffer[index++] = value >> 8;
    uartBuffer[index++] = value;
}

void SerializeInt32(uint32_t value, uint8_t& index)
{
    uartBuffer[index++] = value >> 24;
    uartBuffer[index++] = value >> 16;
    uartBuffer[index++] = value >> 8;
    uartBuffer[index++] = value;
}

void SerializeFloat(float value, uint8_t& index)
{
    uint32_t intValue;
    memcpy(&intValue, &value, sizeof(uint32_t));
    SerializeInt32(intValue, index);
}

void SerializeResetCommand()
{
    uint8_t byteIndex = 0;
    SerializeInt16(Header, byteIndex);
    SerializeInt8(static_cast<uint8_t>(Command::Reset), byteIndex);
}

void SerializeTelemetryData(const TelemetryData& data)
{
    uint8_t byteIndex = 0;
    SerializeInt16(Header, byteIndex);
    SerializeInt8(static_cast<uint8_t>(Command::Point), byteIndex);
    SerializeFloat(data.pitch, byteIndex);
    SerializeFloat(data.roll, byteIndex);
    SerializeInt32(data.timestamp, byteIndex);
}

void HandleReset()
{
    SerializeResetCommand();
    uart_write_bytes(UART_PORT, uartBuffer, sizeof(uartBuffer));
}

void HandleTelemetry(TelemetryData& data)
{
    SerializeTelemetryData(data);
    uart_write_bytes(UART_PORT, uartBuffer, sizeof(uartBuffer));// TODO buffer size
}

void InitUART()
{
    uart_config_t config = {};
    config.baud_rate = UART_BAUD_RATE;
    config.data_bits = UART_DATA_8_BITS;
    config.parity = UART_PARITY_DISABLE;
    config.stop_bits = UART_STOP_BITS_1;
    config.flow_ctrl = UART_HW_FLOWCTRL_DISABLE;
    config.source_clk = UART_SCLK_DEFAULT;

    ESP_ERROR_CHECK(uart_param_config(UART_PORT, &config));
    ESP_ERROR_CHECK(uart_set_pin(UART_PORT, UART_TX_PIN, UART_RX_PIN, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE));
    ESP_ERROR_CHECK(uart_driver_install(UART_PORT, 1024, 1024, 0, nullptr, 0));
}

volatile bool isTimerTriggered = false;

bool OnTimer(gptimer_handle_t timer, const gptimer_alarm_event_data_t* edata, void *user_ctx)
{
    isTimerTriggered = true;
    return false;
}

int64_t lastTime = 0;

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
    static LGFX_Sprite targetSprite(&lcd);
    static LGFX_Sprite bufferSprite(&lcd);

    // Initialize display
    lcd.init();
    lcd.setRotation(0);
    lcd.setColorDepth(16);
    lcd.fillScreen(TFT_BLACK);

    // Load PNG
    size_t pngSize = 0;

    uint8_t* backgroundPngData = loadImage(
        "/littlefs/ah_back_20.png",
        pngSize
    );

    if (!backgroundPngData)
    {
        ESP_LOGE("Main", "PNG loading failed");
        return;
    }

    // Create sprite
    background.setColorDepth(16);
    background.setPsram(true);

    if (!background.createSprite(Config::BackgroundSpriteWidth, Config::BackgroundSpriteHeight))
    {
        ESP_LOGE("Main", "Sprite allocation failed");
        free(backgroundPngData);
        return;
    }

    // Draw PNG into sprite
    background.fillSprite(TFT_BLACK);

    if (!background.drawPng(backgroundPngData, pngSize, 0, 0))
    {
        ESP_LOGE("Main", "PNG decoding failed");
        free(backgroundPngData);
        return;
    }

    free(backgroundPngData);

    background.setPivot(background.width() / 2, background.height() / 2);

    uint8_t* targetPngData = loadImage(
        "/littlefs/ah_target.png",
        pngSize
    );

    if (!targetPngData)
    {
        ESP_LOGE("Main", "PNG loading failed");
        return;
    }

    // Create sprite
    targetSprite.setColorDepth(16);
    targetSprite.setPsram(true);

    if (!targetSprite.createSprite(Config::ScreenWidth, Config::ScreenWidth))
    {
        ESP_LOGE("Main", "Sprite allocation failed");
        free(targetPngData);
        return;
    }

    // Draw PNG into sprite
    targetSprite.fillSprite(TFT_BLACK);

    if (!targetSprite.drawPng(targetPngData, pngSize, 0, 0))
    {
        ESP_LOGE("Main", "PNG decoding failed");
        free(targetPngData);
        return;
    }

    free(targetPngData);

    if (!bufferSprite.createSprite(Config::ScreenWidth, Config::ScreenWidth))
    {
        ESP_LOGE("Main", "Sprite allocation failed");
        return;
    }

    /// UART
    InitUART();

    /// I2C
    uint8_t data[2];
    i2c_master_bus_handle_t bus_handle;
    i2c_master_dev_handle_t dev_handle;
    i2c_master_init(&bus_handle, &dev_handle);
    ESP_LOGI(TAG, "I2C initialized successfully");

    /* Read the MPU9250 WHO_AM_I register, on power up the register should have the value 0x71 */
    ESP_ERROR_CHECK(mpu9250_register_read(dev_handle, MPU9250_WHO_AM_I_REG_ADDR, data, 1));
    ESP_LOGI(TAG, "WHO_AM_I = %X", data[0]);

    /* Demonstrate writing by resetting the MPU9250 */
    ESP_ERROR_CHECK(mpu9250_register_write_byte(dev_handle, MPU9250_PWR_MGMT_1_REG_ADDR, 1 << MPU9250_RESET_BIT));

    mpu9250_register_write_byte(dev_handle, 0x6B, 0x01);
    vTaskDelay(pdMS_TO_TICKS(10));

    mpu9250_register_write_byte(dev_handle, 0x6C, 0x00);

    mpu9250_register_write_byte(dev_handle, 0x1A, 0x04);
    mpu9250_register_write_byte(dev_handle, 0x19, 0x03);

    mpu9250_register_write_byte(dev_handle, 0x1B, 0x10);
    mpu9250_register_write_byte(dev_handle, 0x1C, 0x18);
    mpu9250_register_write_byte(dev_handle, 0x1D, 0x03);

    espp::MadgwickFilter madgwickFilter{ 0.1f };

    struct MPUData 
    {
        int16_t gyroX = 0;
        int16_t gyroY = 0;
        int16_t gyroZ = 0;

        int16_t accelX = 0;
        int16_t accelY = 0;
        int16_t accelZ = 0;
    } MPUData;

    /// Timer
    gptimer_handle_t timer = nullptr;

    gptimer_config_t timerConfig = {};
    timerConfig.clk_src = GPTIMER_CLK_SRC_DEFAULT;
    timerConfig.direction = GPTIMER_COUNT_UP;
    timerConfig.resolution_hz = 100000;
    ESP_ERROR_CHECK(gptimer_new_timer(&timerConfig, &timer));

    gptimer_alarm_config_t timerAlarm = {};
    timerAlarm.alarm_count = 10000;
    timerAlarm.reload_count = 0;
    timerAlarm.flags.auto_reload_on_alarm = true;
    ESP_ERROR_CHECK(gptimer_set_alarm_action(timer, &timerAlarm));

    gptimer_event_callbacks_t callbacks = {};
    callbacks.on_alarm = OnTimer;
    ESP_ERROR_CHECK(gptimer_register_event_callbacks(timer, &callbacks, nullptr));

    ESP_ERROR_CHECK(gptimer_enable(timer));

    ESP_ERROR_CHECK(gptimer_start(timer));


    while (true)
    {
        int64_t now =  esp_timer_get_time();
        float dt = (now - lastTime) / 1000000.f;
        lastTime = now;

        uint8_t gyroData[6];
        ESP_ERROR_CHECK(mpu9250_register_read(dev_handle, GYRO_XOUT_H, gyroData, sizeof(gyroData)));

        auto toInt16 = [](uint8_t high, uint8_t low) -> int16_t
        {
            return static_cast<int16_t>(
                (static_cast<uint16_t>(high) << 8) | low
            );
        };

        MPUData.gyroX = toInt16(gyroData[0], gyroData[1]);
        MPUData.gyroY = toInt16(gyroData[2], gyroData[3]);
        MPUData.gyroZ = toInt16(gyroData[4], gyroData[5]);

        uint8_t accelData[6];
        ESP_ERROR_CHECK(mpu9250_register_read(dev_handle, ACCEL_XOUT_H, accelData, sizeof(accelData)));

        MPUData.accelX = toInt16(accelData[0], accelData[1]);
        MPUData.accelY = toInt16(accelData[2], accelData[3]);
        MPUData.accelZ = toInt16(accelData[4], accelData[5]);

        float accelX_g = MPUData.accelX / 2048.0f;
        float accelY_g = MPUData.accelY / 2048.0f;
        float accelZ_g = MPUData.accelZ / 2048.0f;

        float gyroX_dps = MPUData.gyroX / 32.8f;
        float gyroY_dps = MPUData.gyroY / 32.8f;
        float gyroZ_dps = MPUData.gyroZ / 32.8f;

        constexpr float DEG_TO_RAD = M_PI / 180.0f;

        float gx = gyroX_dps * DEG_TO_RAD;
        float gy = gyroY_dps * DEG_TO_RAD;
        float gz = gyroZ_dps * DEG_TO_RAD;

        madgwickFilter.update(dt, accelX_g, accelY_g, accelZ_g, gx, gy, gz);

        if (isTimerTriggered) {
            isTimerTriggered = false;

            TelemetryData telemetryData;
            float yaw = 0.f;

            madgwickFilter.get_euler(telemetryData.roll, telemetryData.pitch, yaw);
            ESP_LOGI(TAG, "dt: %f Euler: %f, %f, %f", dt, 
                telemetryData.pitch, telemetryData.roll, yaw
            );

            telemetryData.pitch *= -1.f;

            lcd.startWrite();
            float correctedPitch = telemetryData.pitch / 10.f * Config::PixPer10Degrees;
            correctedPitch = std::max(std::min(correctedPitch, Config::PitchMax), -Config::PitchMax);
            bufferSprite.fillScreen(telemetryData.pitch < 0.f ? 0x061F : 0xD321);
            background.setPivot(background.getPivotX(), background.height() / 2 + correctedPitch);
            background.pushRotateZoom(&bufferSprite, Config::ScreenWidth / 2, Config::ScreenHeight / 2, telemetryData.roll, Config::SpriteBackScale, Config::SpriteBackScale);
            targetSprite.pushSprite(&bufferSprite, 0, 0, TFT_BLACK);
            bufferSprite.pushSprite(0, 0);
            lcd.endWrite();

            HandleTelemetry(telemetryData);
        }
    }
}
