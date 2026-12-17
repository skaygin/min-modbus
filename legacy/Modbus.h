#ifndef MODBUS_H
#define MODBUS_H

#include<Arduino.h>
#include <EEPROM.h>

//index==MAX_MODBUS_BUFFER_LEN means overflow (+1 is for this), according to the standard maxpdu=253 bytes, 2 byte added for UnitId and CRC
const byte MAX_MODBUS_PDU_LEN = 70;
const byte MAX_MODBUS_BUFFER_LEN = MAX_MODBUS_PDU_LEN + 3;
const byte MAX_MODBUS_REGISTER_COUNT = (MAX_MODBUS_PDU_LEN - 6) >> 1;

//MODBUS FUNCTION CODES
const byte MODBUS_FUNC_READ_COILS = 01;
const byte MODBUS_FUNC_READ_DISCRETE_INPUTS = 02;
const byte MODBUS_FUNC_READ_HOLDING_REGISTERS = 03;
const byte MODBUS_FUNC_READ_INPUT_REGISTER = 04;
const byte MODBUS_FUNC_WRITE_SINGLE_COIL = 05;
const byte MODBUS_FUNC_WRITE_SINGLE_REGISTER = 06;
const byte MODBUS_FUNC_READ_EXCEPTION_STATUS = 07;
const byte MODBUS_FUNC_WRITE_MULTIPLE_COILS = 15;
const byte MODBUS_FUNC_WRITE_MULTIPLE_REGISTERS = 16;
const byte MODBUS_FUNC_READ_FILE_RECORD = 20;
const byte MODBUS_FUNC_WRITE_FILE_RECORD = 21;
const byte MODBUS_FUNC_MASK_WRITE_REGISTER = 22;
const byte MODBUS_FUNC_READWRITE_MULTIPLE_REGISTERS = 23;
const byte MODBUS_FUNC_READ_FIFO_QUEUE = 24;

//COMMON MODBUS ERROR CODES
const byte MODBUS_ERR_ILLEGAL_FUNCTION = 1;
const byte MODBUS_ERR_ILLEGAL_DATA_ADDRESS = 2;
const byte MODBUS_ERR_ILLEGAL_DATA_VALUE = 3;
const byte MODBUS_ERR_SLAVE_DEVICE_FAILURE = 4;
const byte MODBUS_ERR_ACKNOWLEDGE = 5;
const byte MODBUS_ERR_SLAVE_DEVICE_BUSY = 6;
const byte MODBUS_ERR_NEGATIVE_ACKNOWLEDGE = 7;
const byte MODBUS_ERR_MEMORY_PARITY_ERROR = 8;
const byte MODBUS_ERR_GATEWAY_PATH_UNAVAILABLE = 10;
const byte MODBUS_ERR_GATEWAY_TARGET_DEVICE_FAILED_TO_RESPOND = 11; //THIS IS USED AS TIMEOUT AT THE CLIENT

typedef uint16_t (*ModbusExternalFunc)(bool getter, int16_t param, word addr, uint16_t data);
typedef struct MODBUS_EXTERNAL_FUNCTION
{
  ModbusExternalFunc function;
  int16_t param;
};

/*
word coilfuncIncrement(bool getter, int param, word data)
{ 
  if (getter) return analogRead(param);
  else analogWrite(param, data);
}

const ModbusExternalFunc externalcommands[] PROGMEM = {
  &coilfuncIncrement,
};
*/
typedef enum { RTU = 0, ASCII = 1 } ModbusProtocol;

typedef byte (*ModbusBeforeExecuteFunc)(byte funcCode);
typedef byte (*ModbusReadExceptionStatusFunc)();
typedef byte (*ModbusReadRegisterFunc)(word addr);
typedef byte (*ModbusWriteRegisterFunc)(word addr, word data);
typedef byte (*ModbusWriteCoilFunc)(word addr, bool data);

class ModbusClass
{
  private:
    byte _unitId;
    ModbusProtocol _protocol;
    byte recvbuffer[MAX_MODBUS_BUFFER_LEN]; 
    byte sendbuffer[MAX_MODBUS_BUFFER_LEN]; 
    byte sendindex;
    byte recvindex;
    bool ishalf;
    byte lrc; //ASCII MODE
    word crc; //RTU MODE
    void sendHex(byte b);
    void flushSendBuffer();
    byte executePdu();
    void updateCrc(byte b);
    void tickRTU();
    void tickASCII();
  public:
    ModbusClass();
    ModbusBeforeExecuteFunc beforeExecute;
    ModbusReadExceptionStatusFunc readExceptionStatus;
    ModbusReadRegisterFunc readRegister;
    ModbusWriteRegisterFunc writeRegister;
    ModbusWriteCoilFunc writeCoil;
    void begin(ModbusProtocol protocol, byte unitId, long unsigned int baudRate);
    bool write(byte c);
    void tick();
    //Register Handling Helpers
    bool HandleReadRegisterROM(word start, word addr, const void* ptr, byte byteSize);
    bool HandleReadByteRegisterRAM(word start, word addr, const void* ptr, byte byteSize);
    bool HandleReadWordRegisterRAM(word start, word addr, const void* ptr, byte byteSize);
    bool HandleReadByteRegisterEEPROM(word start, word addr, int offset, byte byteSize);
    bool HandleReadWordRegisterEEPROM(word start, word addr, int offset, byte byteSize);
    bool HandleWriteByteRegisterRAM(word start, word addr, word data, const void* ptr, byte byteSize);
    bool HandleWriteWordRegisterRAM(word start, word addr, word data, const void* ptr, byte byteSize);
    bool HandleWriteByteRegisterEEPROM(word start, word addr, word data, int offset, byte byteSize);
    bool HandleWriteWordRegisterEEPROM(word start, word addr, word data, int offset, byte byteSize);
    bool HandleExternalReadFunction(word start, word addr, const void* ptr, byte byteSize);
    bool HandleExternalWriteFunction(word start, word addr, word data, const void* ptr, byte byteSize);
};

extern char ConvertToHexNibble(byte b);
extern byte ConvertFromHexNibble(char hexchar); //returns 0xFF if not a hex digit


extern ModbusClass Modbus;

#endif
