#ifndef CONFIG_H
#define CONFIG_H

#include <stdint.h>
#include "driver/uart.h"
#include "hal/gpio_types.h"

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

namespace ah
{
    static const char* TAG = "_";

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
    constexpr gpio_num_t UART_TX_PIN = GPIO_NUM_17;
    constexpr gpio_num_t UART_RX_PIN = GPIO_NUM_18;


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
}

#endif