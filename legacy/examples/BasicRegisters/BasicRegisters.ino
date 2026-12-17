// Basic register map: constants in flash, RAM variables, EEPROM bytes and
// a function register, served over Modbus ASCII on the default Serial port.
//
//   0x0000..0x0002  read   constants in flash (ROM)
//   0x0100..0x0103  read   status bytes in RAM
//   0x0200..0x0201  r/w    word variables in RAM
//   0x0900..0x090F  r/w    bytes in EEPROM (settings)
//   0x5000          r/w    function register: the built-in LED pin
#include <EEPROM.h>
#include "Modbus.h"

const word regROM[] PROGMEM = { 0x0001, 0x0002, 0x0100 };
byte statusBytes[4];
word wordVars[2];

// A function register: called with getter == true to read, false to write.
uint16_t ledFunction(bool getter, int16_t param, word addr, uint16_t data)
{
  if (getter) return digitalRead(param);
  digitalWrite(param, data ? HIGH : LOW);
  return 0;
}

const MODBUS_EXTERNAL_FUNCTION regFunctions[] PROGMEM = {
  { &ledFunction, LED_BUILTIN },
};

// The map is a chain of helpers. Each one returns true when the address is
// inside its range and has answered; a non-zero return value is a Modbus
// exception code.
byte ReadRegister(word addr)
{
  if (Modbus.HandleReadRegisterROM(0x0000, addr, &regROM, sizeof(regROM))) return 0;
  if (Modbus.HandleReadByteRegisterRAM(0x0100, addr, &statusBytes, sizeof(statusBytes))) return 0;
  if (Modbus.HandleReadWordRegisterRAM(0x0200, addr, &wordVars, sizeof(wordVars))) return 0;
  if (Modbus.HandleReadByteRegisterEEPROM(0x0900, addr, 0, 16)) return 0;
  if (Modbus.HandleExternalReadFunction(0x5000, addr, &regFunctions, sizeof(regFunctions))) return 0;
  return MODBUS_ERR_ILLEGAL_DATA_ADDRESS;
}

byte WriteRegister(word addr, word data)
{
  if (Modbus.HandleWriteWordRegisterRAM(0x0200, addr, data, &wordVars, sizeof(wordVars))) return 0;
  if (Modbus.HandleWriteByteRegisterEEPROM(0x0900, addr, data, 0, 16)) return 0;
  if (Modbus.HandleExternalWriteFunction(0x5000, addr, data, &regFunctions, sizeof(regFunctions))) return 0;
  return MODBUS_ERR_ILLEGAL_DATA_ADDRESS;
}

void setup()
{
  pinMode(LED_BUILTIN, OUTPUT);
  Modbus.readRegister = &ReadRegister;
  Modbus.writeRegister = &WriteRegister;
  Modbus.begin(ASCII, 1, 9600); // protocol, unit id, baud rate
}

void loop()
{
  statusBytes[0] = (byte)(millis() >> 10); // changes about once a second
  Modbus.tick();
}
