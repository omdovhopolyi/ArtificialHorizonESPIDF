#ifndef TELEMETRY_H
#define TELEMETRY_H

#include "common/Component.hpp"
#include "madgwick_filter.hpp"
#include "driver/i2c_master.h"
#include <esp_err.h>

namespace ah
{
    struct MPURawData 
    {
        int16_t gyroX = 0;
        int16_t gyroY = 0;
        int16_t gyroZ = 0;

        int16_t accelX = 0;
        int16_t accelY = 0;
        int16_t accelZ = 0;
    };

    class Telemetry final
        : public Component
    {
    public:
        void Init() override;
        void Update();
        void HandleTelemetry(TelemetryData& data) override;

    private:
        esp_err_t RegisterRead(i2c_master_dev_handle_t dev_handle, uint8_t reg_addr, uint8_t* data, size_t len);
        esp_err_t RegisterWriteByte(i2c_master_dev_handle_t dev_handle, uint8_t reg_addr, uint8_t data);
        void I2CMasterInit(i2c_master_bus_handle_t* bus_handle, i2c_master_dev_handle_t* dev_handle);
        
        static int16_t ToInt16(uint8_t high, uint8_t low);

    private:
        i2c_master_bus_handle_t _busHandle = nullptr;
        i2c_master_dev_handle_t _devHandle = nullptr;
        espp::MadgwickFilter _madgwickFilter { 0.1f };

        int64_t _lastTimestamp = 0LL;
    };
}

#endif
