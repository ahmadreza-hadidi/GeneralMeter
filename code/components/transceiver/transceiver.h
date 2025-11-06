/* Define to prevent recursive inclusion -------------------------------------*/
#pragma once
#ifndef __TRANSCEIVER_H__
#define __TRANSCEIVER_H__

/* Includes ------------------------------------------------------------------*/
#include <stdint.h>
#include <stdbool.h>

#define PACKED __attribute__((packed))

/* Exported constants --------------------------------------------------------*/
#define PC_ADDR 0
#define MODEM_ADDR 1
#define WATERMETER_ADDR 2
#define POWERMETER_ADDR 3
#define GAZMETER_ADDR 4

/* Exported types ------------------------------------------------------------*/
// RS485 ------------------------------
typedef enum _ResponseCode {
	ResponseCode_OK = 0,
	ResponseCode_Error = 1
} ResponseCode_t;

typedef struct _CommandResponse {
	uint8_t ResponseCodde;
} PACKED CommandResponse_t;

typedef struct _DeviceVersion {
	uint8_t Major;
	uint8_t Minor;
	uint8_t Revision;
	uint8_t RESERVED;
} PACKED Version_t;

// Meter Device -----------------------
typedef enum _Device_State {
	DeviceState_Unknown = 0,
	DeviceState_Normal,

	DeviceState_Offline = 10,

	DeviceState_Initializing = 150,
	DeviceState_SDCardInitialized = 151,
} Device_State_t;

typedef enum _ValueError {
	ValueState_NoError = 0,
	ValueState_NegativeRateError = 1<<0,
	ValueState_RateTooHigh = 1<<1,
} Value_State_t;

typedef struct _DeviceID {
	uint64_t UUID;
	char Name[7];
	uint8_t Type;
	Version_t FirmwareVersion;
} PACKED Device_ID_t;

typedef struct _DeviceData {
	float PreValue;
	float Value;
	char ValueStr[16];
	uint32_t WorkTime;
	uint8_t ValueState;
	uint8_t DeviceState;
} PACKED Device_Data_t;

typedef struct _DeviceMeterData {
	Device_ID_t ID;
	Device_Data_t Data;
} PACKED Device_MeterData_t;

typedef struct _DeviceInitData {
	Device_ID_t ID;
	uint8_t Status;
} PACKED Device_StatusData_t;

// Modem Data ---------------------------------
typedef struct ModemInfo {
	uint64_t IMEI;
	uint64_t Timestamp;
	uint8_t IPAddress[4];
	Version_t Version;

	uint8_t NetworkStatus;
	uint8_t SignalQuality;

	uint16_t RESERVED1;
	uint32_t RESERVED2;
} PACKED Modem_Info_t;

typedef struct ModemSMS {
	char TelephoneNumber[32];
	char Message[512 - 32];
} PACKED Modem_SMS_t;

typedef struct ModemTimestamp {
	uint64_t Unixtimestamp;
} PACKED Modem_Time_t;

// Log --------------------------------
typedef enum _LogLevel {
	LogLevel_Fatal = 'F',
	LogLevel_Error = 'E',
	LogLevel_Warning = 'W',
	LogLevel_Info = 'I',
	LogLevel_Debug = 'D',
} LogLevel_t;

typedef struct _LogMessage {
	uint8_t Level;
	char Tag[7];
	char Message[128];
} PACKED LogMessage_t;

// Commands
typedef enum _Packet_Command {
	Command_None = 0,

	Command_Modem_SetUnixtimestamp_Request = 1,
	Command_Modem_SetUnixtimestamp_Response = 2,

	Command_Modem_Unixtimestamp_Broadcast = 3,

	Command_Modem_Restart_Request = 8,
	Command_Modem_Restart_Response = 9,

	Command_Modem_Info_Request = 10,
	Command_Modem_Info_Response = 11,

	Command_Modem_Config_Request = 12,
	Command_Modem_Config_Response = 13,

	Command_Modem_SendSMS_Request = 14,
	Command_Modem_SendSMS_Response = 15,
	Command_Modem_SmsMessage_Request = 16,
	Command_Modem_SmsMessage_Response = 17,

	Command_Modem_SetCA_Request = 18,
	Command_Modem_SetCA_Response = 19,
	Command_Modem_SetCC_Request = 20,
	Command_Modem_SetCC_Response = 21,
	Command_Modem_SetCK_Request = 22,
	Command_Modem_SetCK_Response = 23,

	Command_Modem_MeterData_Request = 30,
	Command_Modem_MeterData_Response = 31,

	Command_Modem_MeterStatus_Request = 32,
	Command_Modem_MeterStatus_Response = 33,

	Command_Meters_RestartAll_Request = 50,

	Command_Log_Message_Request = 100,
} Transceiver_Command_t;

typedef struct _TransceiverHeader {
	uint8_t Header[2]; // AB AB
	uint16_t DataSize;
	uint8_t Command;
	uint8_t Checksum;
} PACKED Transceiver_Header_t;

class Transceiver {
public:
    Transceiver(uint16_t maxSize);
    ~Transceiver();
	Transceiver_Header_t ReceivedHeader;
	uint8_t *ReceivedData;

	void Init(void);

    bool Process(void);
    bool Send(Transceiver_Command_t command, const void *pData, uint16_t length);
	void SendResponseCode(Transceiver_Command_t respCommand, ResponseCode_t code);
    void SendLogMessage(uint8_t level, const char* tag, const char* message);

	void SendDeviceState(Device_ID_t *devID, uint8_t deviseState);
	void SendDeviceData(Device_ID_t *devID, Device_Data_t *devData);

	bool WaitForResponse(uint32_t timeout);
	bool WaitForResponseOK(Transceiver_Command_t respCommand, uint32_t timeout);
	bool WaitForCommandResponse(Transceiver_Command_t respCommand, uint32_t timeout);

private:
	uint8_t _addr;
	uint16_t _maxSize;
	uint32_t _packetPointer;
	uint32_t _lastDataReceiveTime;
	uint8_t _lastLogLevel;
    bool checkPacket();
};

extern Transceiver rs485Transceiver;
extern Device_ID_t Device_ID;

#endif // __TRANSCEIVER_H__
