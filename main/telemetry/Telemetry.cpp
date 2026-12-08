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

        I2CMasterInit();
        ESP_LOGI("[Telemetry::Init]", "I2C initialized successfully");

        /* Read the MPU9250 WHO_AM_I register, on power up the register should have the value 0x71 */
        ESP_ERROR_CHECK(RegisterRead(Config::MPU9250_WhoAmIAddr, &data, 1));

        ESP_LOGI("[Telemetry::Init]", "WHO_AM_I = %X", data);

        //ESP_ERROR_CHECK(RegisterWriteByte(dev_handle, MPU9250_PWR_MGMT_1_REG_ADDR, 1 << MPU9250_RESET_BIT));

        ESP_LOGI("[Telemetry::Init]", "Configuring...");
        RegisterWriteByte(Config::MPU9250_PwrMgmt1Addr, Config::MPU9250_PwrMgmt1Value);
        vTaskDelay(pdMS_TO_TICKS(10));

        RegisterWriteByte(Config::MPU9250_PwrMgmt2Addr, Config::MPU9250_PwrMgmt2Value);
        RegisterWriteByte(Config::MPU9250_GyroDLPFAddr, Config::MPU9250_GyroDLPFValue);
        RegisterWriteByte(Config::MPU9250_SmplrtDivAddr, Config::MPU9250_SmplrtDivValue);
        RegisterWriteByte(Config::MPU9250_GyroConfigAddr, Config::MPU9250_GyroConfigValue);
        RegisterWriteByte(Config::MPU9250_AccelConfigAddr, Config::MPU9250_AccelConfigValue);
        RegisterWriteByte(Config::MPU9250_AccelDLPFAddr, Config::MPU9250_AccelDLPFValue);

        ESP_LOGI("[Telemetry::Init]", "Ready!");
    }

    void Telemetry::Update()
    {
        int64_t now =  esp_timer_get_time();
        float dt = (now - _lastTimestamp) / 1000000.f;
        _lastTimestamp = now;

        MPURawData rawData;

        uint8_t dataArray[6];
        ESP_ERROR_CHECK(RegisterRead(Config::MPU9250_GyroXoutH, dataArray, sizeof(dataArray)));

        rawData.gyroX = ToInt16(dataArray[0], dataArray[1]);
        rawData.gyroY = ToInt16(dataArray[2], dataArray[3]);
        rawData.gyroZ = ToInt16(dataArray[4], dataArray[5]);

        ESP_ERROR_CHECK(RegisterRead(Config::MPU9250_AccelXoutH, dataArray, sizeof(dataArray)));

        rawData.accelX = ToInt16(dataArray[0], dataArray[1]);
        rawData.accelY = ToInt16(dataArray[2], dataArray[3]);
        rawData.accelZ = ToInt16(dataArray[4], dataArray[5]);

        float accelGX = rawData.accelX / Config::MPU9250_AccelSencitivity;
        float accelGY = rawData.accelY / Config::MPU9250_AccelSencitivity;
        float accelGZ = rawData.accelZ / Config::MPU9250_AccelSencitivity;

        float gyroDPSX = rawData.gyroX / Config::MPU9250_GyroSencitivity;
        float gyroDPSY = rawData.gyroY / Config::MPU9250_GyroSencitivity;
        float gyroDPSZ = rawData.gyroZ / Config::MPU9250_GyroSencitivity;

        float gx = gyroDPSX * DEG_TO_RAD;
        float gy = gyroDPSY * DEG_TO_RAD;
        float gz = gyroDPSZ * DEG_TO_RAD;

        _madgwickFilter.update(dt, accelGX, accelGY, accelGZ, gx, gy, gz);
    }

    void Telemetry::HandleTelemetry(TelemetryData& data)
    {
        float yaw = 0.f;
        _madgwickFilter.get_euler(data.roll, data.pitch, yaw);
        data.pitch *= -1.f;
        data.timestamp = static_cast<uint32_t>(esp_timer_get_time() / 1000.f);

        ESP_LOGI("[Telemetry::HandleTelemetry]", "Euler: %f, %f, %f", data.pitch, data.roll, yaw);
    }

    esp_err_t Telemetry::RegisterRead(uint8_t regAddr, uint8_t* data, size_t len)
    {
        return i2c_master_transmit_receive(_devHandle, &regAddr, 1, data, len, Config::I2C_TimeoutMs);
    }

    esp_err_t Telemetry::RegisterWriteByte(uint8_t regAddr, uint8_t data)
    {
        uint8_t buffer[2] = {regAddr, data};
        return i2c_master_transmit(_devHandle, buffer, sizeof(buffer), Config::I2C_TimeoutMs);
    }

    void Telemetry::I2CMasterInit()
    {
        i2c_master_bus_config_t busConfig = {};
        busConfig.i2c_port = Config::I2C_PortNum;
        busConfig.sda_io_num = Config::I2C_SdaPin;
        busConfig.scl_io_num = Config::I2C_SclPin;
        busConfig.clk_source = I2C_CLK_SRC_DEFAULT;
        busConfig.glitch_ignore_cnt = Config::I2C_GlitchIgnoreCount;
        busConfig.flags.enable_internal_pullup = true;
        ESP_ERROR_CHECK(i2c_new_master_bus(&busConfig, &_busHandle));

        i2c_device_config_t devConfig = {};
        devConfig.dev_addr_length = I2C_ADDR_BIT_LEN_7;
        devConfig.device_address = Config::MPU9250_SensorAddr;
        devConfig.scl_speed_hz = Config::I2C_FreqHZ;
        ESP_ERROR_CHECK(i2c_master_bus_add_device(_busHandle, &devConfig, &_devHandle));
    }

    int16_t Telemetry::ToInt16(uint8_t high, uint8_t low)
    {
        return static_cast<int16_t>((static_cast<uint16_t>(high) << 8) | low);
    }
}
