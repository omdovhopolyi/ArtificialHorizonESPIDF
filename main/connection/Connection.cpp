#include "connection/Connection.hpp"
#include "common/TelemetryData.hpp"
#include "common/Config.hpp"
#include "driver/uart.h"

namespace ah
{
    static constexpr uint16_t Header = 0xAA55;

    void Connection::Init()
    {
        InitUART();
        HandleReset();        
    }

    void Connection::HandleReset()
    {
        SerializeResetCommand();
        uart_write_bytes(Config::UART_Port, _uartBuffer, sizeof(_uartBuffer));
    }

    void Connection::HandleTelemetry(TelemetryData& data)
    {
        SerializeTelemetryData(data);
        uart_write_bytes(Config::UART_Port, _uartBuffer, sizeof(_uartBuffer));// TODO buffer size
    }

    void Connection::SerializeInt8(uint8_t value, uint8_t& index)
    {
        _uartBuffer[index++] = value;
    }

    void Connection::SerializeInt16(uint16_t value, uint8_t& index)
    {
        _uartBuffer[index++] = value >> 8;
        _uartBuffer[index++] = value;
    }

    void Connection::SerializeInt32(uint32_t value, uint8_t& index)
    {
        _uartBuffer[index++] = value >> 24;
        _uartBuffer[index++] = value >> 16;
        _uartBuffer[index++] = value >> 8;
        _uartBuffer[index++] = value;
    }

    void Connection::SerializeFloat(float value, uint8_t& index)
    {
        uint32_t intValue;
        memcpy(&intValue, &value, sizeof(uint32_t));
        SerializeInt32(intValue, index);
    }

    void Connection::SerializeResetCommand()
    {
        uint8_t byteIndex = 0;
        SerializeInt16(Header, byteIndex);
        SerializeInt8(static_cast<uint8_t>(Command::Reset), byteIndex);
    }

    void Connection::SerializeTelemetryData(const TelemetryData& data)
    {
        uint8_t byteIndex = 0;
        SerializeInt16(Header, byteIndex);
        SerializeInt8(static_cast<uint8_t>(Command::Point), byteIndex);
        SerializeFloat(data.pitch, byteIndex);
        SerializeFloat(data.roll, byteIndex);
        SerializeInt32(data.timestamp, byteIndex);
    }

    void Connection::InitUART()
    {
        uart_config_t config = {};
        config.baud_rate = Config::UART_BaudRate;
        config.data_bits = UART_DATA_8_BITS;
        config.parity = UART_PARITY_DISABLE;
        config.stop_bits = UART_STOP_BITS_1;
        config.flow_ctrl = UART_HW_FLOWCTRL_DISABLE;
        config.source_clk = UART_SCLK_DEFAULT;

        ESP_ERROR_CHECK(uart_param_config(Config::UART_Port, &config));
        ESP_ERROR_CHECK(uart_set_pin(Config::UART_Port, Config::UART_TxPin, Config::UART_RxPin, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE));
        ESP_ERROR_CHECK(uart_driver_install(Config::UART_Port, Config::UART_BufferSize, Config::UART_BufferSize, 0, nullptr, 0));
    }
}
