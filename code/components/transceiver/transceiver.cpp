#include "transceiver.h"
#include <string.h>

#include "driver/uart.h"
#include "driver/gpio.h"

#include <stdlib.h>
#include "esp_log.h"
#include "esp_timer.h"
#include "esp_err.h"

#include "../../include/defines.h"

#define RS485_DIR_PIN GPIO_NUM_12 // Define the RS485 direction pin, change as needed
#define RS485_UART UART_NUM_0

Transceiver rs485Transceiver(1024);

Transceiver::Transceiver(uint16_t maxSize) : _maxSize(maxSize), _packetPointer(0)
{
    ReceivedData = (uint8_t *)malloc(maxSize);
}

void Transceiver::Init(void)
{
    gpio_config_t io_conf = {
        .pin_bit_mask = (1ULL << RS485_DIR_PIN),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE
    };
    gpio_config(&io_conf);

    uart_config_t uart_config = {
        .baud_rate = 115200,
        .data_bits = UART_DATA_8_BITS,
        .parity = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
        .source_clk = UART_SCLK_DEFAULT,
    };
    
    // Configure UART parameters
    ESP_ERROR_CHECK(uart_param_config(RS485_UART, &uart_config));
    
    // Set UART pins
    ESP_ERROR_CHECK(uart_set_pin(RS485_UART, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE, 
                                UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE));
    
    // Install UART driver
    ESP_ERROR_CHECK(uart_driver_install(RS485_UART, 1024, 0, 0, NULL, 0));
}

Transceiver::~Transceiver()
{
    if (ReceivedData)
    {
        free(ReceivedData);
    }
}

bool Transceiver::Process(void)
{
    if (_packetPointer > 0 && (millis() - _lastDataReceiveTime > 500))
    {
        _packetPointer = 0;
    }

    uint8_t byte = 0;

    while (uart_read_bytes(RS485_UART, &byte, 1, 0) > 0) 
    {
        if (_packetPointer < sizeof(Transceiver_Header_t))
        {
            ((uint8_t *)&ReceivedHeader)[_packetPointer++] = byte;
            _lastDataReceiveTime = millis();
            if (_packetPointer == 2)
            {
                // Check for header
                if (ReceivedHeader.Header[0] != 0xAB || ReceivedHeader.Header[1] != 0xAB)
                {
                    ReceivedHeader.Header[0] = ReceivedHeader.Header[1];
                    _packetPointer = 1;
                }
            }
            else if (_packetPointer == sizeof(Transceiver_Header_t) && ReceivedHeader.DataSize == 0)
            {
                _packetPointer = 0;
                return checkPacket();
            }
        }
        else if (_packetPointer >= sizeof(Transceiver_Header_t))
        {
            if (_packetPointer < _maxSize)
            {
                ReceivedData[_packetPointer - sizeof(Transceiver_Header_t)] = byte;
            }
            _packetPointer++;

            if (_packetPointer == sizeof(Transceiver_Header_t) + ReceivedHeader.DataSize)
            {
                _packetPointer = 0;
                return checkPacket();
            }
        }
    }

    return false;
}

bool Transceiver::checkPacket(void)
{
    // Check for checksum
    uint8_t calculatedChecksum = 0;
    for (uint32_t i = 0; i < sizeof(Transceiver_Header_t); i++)
    {
        calculatedChecksum ^= ((uint8_t *)&ReceivedHeader)[i];
    }
    for (uint32_t i = 0; i < ReceivedHeader.DataSize; i++)
    {
        calculatedChecksum ^= ReceivedData[i];
    }

    // If wrong checksum
    if (calculatedChecksum != 0)
    {
        return false;
    }

    // Packet is ready for parse
    return true;
}

bool Transceiver::Send(Transceiver_Command_t command, const void *pData, uint16_t length)
{
    uint8_t checksum = 0;

    Transceiver_Header_t header;
    memset(&header, 0, sizeof(Transceiver_Header_t));
    header.Header[0] = 0xAB;
    header.Header[1] = 0xAB;
    header.Command = command;
    header.DataSize = (pData && length) ? length : 0;
    header.Checksum = 0;
    

    // Calculate checksum
    for (uint32_t i = 0; i < sizeof(Transceiver_Header_t); i++)
    {
        checksum ^= ((uint8_t *)&header)[i];
    }
    for (uint32_t i = 0; i < header.DataSize; i++)
    {
        checksum ^= ((uint8_t *)pData)[i];
    }
    header.Checksum = checksum;

    // Clean Receive buffer
    uart_flush_input(RS485_UART);

    // Sending
    // set RS485 direction pin
    gpio_set_level(RS485_DIR_PIN, 1); // Set RS485 to transmit mode

    uart_write_bytes(RS485_UART, (const char *)&header, sizeof(Transceiver_Header_t));
    if (pData && header.DataSize)
    {
        uart_write_bytes(RS485_UART, (const char *)pData, header.DataSize);
    }
    uart_wait_tx_done(RS485_UART, portMAX_DELAY);
    gpio_set_level(RS485_DIR_PIN, 0); // Set RS485 back to receive mode
    
    return true;
}

void Transceiver::SendResponseCode(Transceiver_Command_t respCommand, ResponseCode_t code)
{
    CommandResponse_t response;
    response.ResponseCodde = code;
    Send(respCommand, &response, sizeof(CommandResponse_t));
}

bool Transceiver::WaitForResponse(uint32_t timeout)
{
    uint32_t startTime = millis();
    while (millis() - startTime < timeout)
    {
        if (Process())
            return true;
    }
    return false;
}

bool Transceiver::WaitForResponseOK(Transceiver_Command_t respCommand, uint32_t timeout)
{
    if (WaitForResponse(timeout))
    {
        if (ReceivedHeader.Command == respCommand)
        {
            return ((CommandResponse_t *)ReceivedData)->ResponseCodde == ResponseCode_OK;
        }
    }
    return false;
}

bool Transceiver::WaitForCommandResponse(Transceiver_Command_t respCommand, uint32_t timeout)
{
    if (WaitForResponse(timeout))
    {
        if (ReceivedHeader.Command == respCommand)
        {
            return true;
        }
    }
    return false;
}

void Transceiver::SendLogMessage(uint8_t level, const char* tag, const char* message)
{
    if (tag == nullptr || message == nullptr)
    {
        return; // Invalid parameters
    }

    LogMessage_t logMessage;
    memset(&logMessage, 0, sizeof(LogMessage_t));
    size_t messageLen = strlen(message);
    
    if (level == 0) {
        if (messageLen > 3 && message[2] == '(') {
            level = message[0];
            _lastLogLevel = level;
        } else {
            level = _lastLogLevel;
        }
    }

    logMessage.Level = level;
    strncpy(logMessage.Tag, tag, sizeof(logMessage.Tag) - 1);
    memcpy(logMessage.Message, message, 
           messageLen < sizeof(logMessage.Message) ? 
           messageLen : sizeof(logMessage.Message) - 1);

    Send(Command_Log_Message_Request, &logMessage, messageLen + 8);
}

void Transceiver::SendDeviceState(Device_ID_t *devID, uint8_t deviseState) {
    Device_StatusData_t meterStatus;
    memset(&meterStatus, 0, sizeof(Device_StatusData_t));

    meterStatus.ID = *devID;
    meterStatus.Status = deviseState;

    rs485Transceiver.Send(Command_Modem_MeterStatus_Request, &meterStatus, sizeof(Device_StatusData_t));
}

void Transceiver::SendDeviceData(Device_ID_t *devID, Device_Data_t *devData) {
    Device_MeterData_t meterData;
    memset(&meterData, 0, sizeof(Device_MeterData_t));

    meterData.ID = *devID;
    meterData.Data = *devData;

    rs485Transceiver.Send(Command_Modem_MeterData_Request, &meterData, sizeof(Device_MeterData_t));
}