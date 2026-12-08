#include "telemetry/Telemetry.hpp"
#include "esp_timer.h"
#include "common/Config.hpp"
#include "common/TelemetryData.hpp"

namespace ah
{
    constexpr float DEG_TO_RAD = M_PI / 180.0f;

    void Telemetry::Init()
    {
        uint8_t data;

        I2CMasterInit(&_busHandle, &_devHandle);
        ESP_LOGI(ah::TAG, "I2C initialized successfully");

        /* Read the MPU9250 WHO_AM_I register, on power up the register should have the value 0x71 */
        ESP_ERROR_CHECK(RegisterRead(_devHandle, MPU9250_WHO_AM_I_REG_ADDR, &data, 1));

        ESP_LOGI(ah::TAG, "WHO_AM_I = %X", data);

        //ESP_ERROR_CHECK(RegisterWriteByte(dev_handle, MPU9250_PWR_MGMT_1_REG_ADDR, 1 << MPU9250_RESET_BIT));

        ESP_LOGI(ah::TAG, "Configuring...");
        RegisterWriteByte(_devHandle, 0x6B, 0x01);
        vTaskDelay(pdMS_TO_TICKS(10));

        RegisterWriteByte(_devHandle, 0x6C, 0x00);
        RegisterWriteByte(_devHandle, 0x1A, 0x04);
        RegisterWriteByte(_devHandle, 0x19, 0x03);
        RegisterWriteByte(_devHandle, 0x1B, 0x10);
        RegisterWriteByte(_devHandle, 0x1C, 0x18);
        RegisterWriteByte(_devHandle, 0x1D, 0x03);

        ESP_LOGI(ah::TAG, "Ready!");
    }

    void Telemetry::Update()
    {
        int64_t now =  esp_timer_get_time();
        float dt = (now - _lastTimestamp) / 1000000.f;
        _lastTimestamp = now;

        MPURawData rawData;

        uint8_t dataArray[6];
        ESP_ERROR_CHECK(RegisterRead(_devHandle, ah::GYRO_XOUT_H, dataArray, sizeof(dataArray)));

        rawData.gyroX = ToInt16(dataArray[0], dataArray[1]);
        rawData.gyroY = ToInt16(dataArray[2], dataArray[3]);
        rawData.gyroZ = ToInt16(dataArray[4], dataArray[5]);

        ESP_ERROR_CHECK(RegisterRead(_devHandle, ah::ACCEL_XOUT_H, dataArray, sizeof(dataArray)));

        rawData.accelX = ToInt16(dataArray[0], dataArray[1]);
        rawData.accelY = ToInt16(dataArray[2], dataArray[3]);
        rawData.accelZ = ToInt16(dataArray[4], dataArray[5]);

        float accelX_g = rawData.accelX / 2048.0f;
        float accelY_g = rawData.accelY / 2048.0f;
        float accelZ_g = rawData.accelZ / 2048.0f;

        float gyroX_dps = rawData.gyroX / 32.8f;
        float gyroY_dps = rawData.gyroY / 32.8f;
        float gyroZ_dps = rawData.gyroZ / 32.8f;

        float gx = gyroX_dps * DEG_TO_RAD;
        float gy = gyroY_dps * DEG_TO_RAD;
        float gz = gyroZ_dps * DEG_TO_RAD;

        _madgwickFilter.update(dt, accelX_g, accelY_g, accelZ_g, gx, gy, gz);
    }

    void Telemetry::HandleTelemetry(TelemetryData& data)
    {
        float yaw = 0.f;
        _madgwickFilter.get_euler(data.roll, data.pitch, yaw);
        data.pitch *= -1.f;
        ESP_LOGI(ah::TAG, "Euler: %f, %f, %f", data.pitch, data.roll, yaw);
    }

    esp_err_t Telemetry::RegisterRead(i2c_master_dev_handle_t dev_handle, uint8_t reg_addr, uint8_t* data, size_t len)
    {
        return i2c_master_transmit_receive(dev_handle, &reg_addr, 1, data, len, I2C_MASTER_TIMEOUT_MS);
    }

    esp_err_t Telemetry::RegisterWriteByte(i2c_master_dev_handle_t dev_handle, uint8_t reg_addr, uint8_t data)
    {
        uint8_t write_buf[2] = {reg_addr, data};
        return i2c_master_transmit(dev_handle, write_buf, sizeof(write_buf), I2C_MASTER_TIMEOUT_MS);
    }

    void Telemetry::I2CMasterInit(i2c_master_bus_handle_t* bus_handle, i2c_master_dev_handle_t* dev_handle)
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

    int16_t Telemetry::ToInt16(uint8_t high, uint8_t low)
    {
        return static_cast<int16_t>((static_cast<uint16_t>(high) << 8) | low);
    }
}
