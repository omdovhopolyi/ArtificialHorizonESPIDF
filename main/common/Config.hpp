#ifndef CONFIG_H
#define CONFIG_H

#include <stdint.h>
#include "driver/uart.h"
#include "driver/i2c.h"
#include "hal/gpio_types.h"

namespace ah
{
    struct Config
    {
        // MPU 9250 Config
        static constexpr uint8_t MPU9250_WhoAmIAddr = 0x75;
        static constexpr uint16_t MPU9250_SensorAddr = 0x68;

        static constexpr uint8_t MPU9250_PwrMgmt1Addr = 0x6B;
        static constexpr uint8_t MPU9250_PwrMgmt2Addr = 0x6C;
        static constexpr uint8_t MPU9250_GyroDLPFAddr = 0x1A;
        static constexpr uint8_t MPU9250_SmplrtDivAddr = 0x19;
        static constexpr uint8_t MPU9250_GyroConfigAddr = 0x1B;
        static constexpr uint8_t MPU9250_AccelConfigAddr = 0x1C;
        static constexpr uint8_t MPU9250_AccelDLPFAddr = 0x1D;

        static constexpr uint8_t MPU9250_PwrMgmt1Value = 0x01;	// Wake up, use X-gyro PLL clock
        static constexpr uint8_t MPU9250_PwrMgmt2Value = 0x00;	// Enable all axes
        static constexpr uint8_t MPU9250_GyroDLPFValue = 0x05;	// Gyroscope DLPF 20 Hz
        static constexpr uint8_t MPU9250_SmplrtDivValue = 0x03;	// 250 Hz output
        static constexpr uint8_t MPU9250_GyroConfigValue = 0x10; // ±1000°/s, gyro DLPF enabled
        static constexpr uint8_t MPU9250_AccelConfigValue = 0x10; // ±8g
        static constexpr uint8_t MPU9250_AccelDLPFValue = 0x03;	// Accelerometer DLPF approximately 45 Hz

        static constexpr float MPU9250_GyroSencitivity = 32.8f;
        static constexpr float MPU9250_AccelSencitivity = 4096.f;

        static constexpr uint8_t MPU9250_AccelXoutH = 0x3B;
        static constexpr uint8_t MPU9250_GyroXoutH = 0x43;

        // I2C Config
        static constexpr gpio_num_t I2C_SclPin = GPIO_NUM_9;
        static constexpr gpio_num_t I2C_SdaPin = GPIO_NUM_8;
        static constexpr i2c_port_t I2C_PortNum = I2C_NUM_0;
        static constexpr uint32_t I2C_FreqHZ = 100000;
        static constexpr uint8_t I2C_GlitchIgnoreCount = 7;
        static constexpr int I2C_TimeoutMs = 1000;
        
        // UART Config
        static constexpr uart_port_t UART_Port = UART_NUM_1;
        static constexpr unsigned long UART_BaudRate = 115200;
        static constexpr int UART_BufferSize = 1024;
        static constexpr gpio_num_t UART_TxPin = GPIO_NUM_17;
        static constexpr gpio_num_t UART_RxPin = GPIO_NUM_18;

        // DISPLAY Config
        static constexpr uint32_t Display_BusFreqWrite = 27000000;

        static constexpr uint16_t Display_PixPer10Degrees = 24;
        inline static constexpr float Display_PitchMax = 60.f;
        static constexpr float Display_SpriteBackScale = 1.3f;
        
        static constexpr int Display_ColorBrown = 0x061F;
        static constexpr int Display_ColorBlue = 0xD321;

        static constexpr uint8_t Display_PinDC = GPIO_NUM_6;
        static constexpr uint8_t Display_PinRST = GPIO_NUM_7;
        static constexpr uint8_t Display_PinCS = GPIO_NUM_10;
        static constexpr uint8_t Display_PinMOSI = GPIO_NUM_11;
        static constexpr uint8_t Display_PinSCLK = GPIO_NUM_12;

        static constexpr uint16_t Display_ScreenWidth = 128;
        static constexpr uint16_t Display_ScreenHeight = 128;
        static constexpr uint8_t Display_ScreenColorDepth = 16;
        static constexpr uint8_t Display_ScreenOrientation = 0;

        static constexpr uint16_t Display_BackgroundSpriteWidth = 196;
        static constexpr uint16_t Display_BackgroundSpriteHeight = 197;
        static constexpr uint8_t Display_BackgroundSpriteColorDepth = 16;
        static constexpr uint8_t Display_TargetSpriteColorDepth = 16;

        // TIMER Config
        static constexpr uint32_t Timer_ResolutionHz = 100000;
        static constexpr uint32_t Timer_AlarmPeriod = 3333;
    };
}

#endif