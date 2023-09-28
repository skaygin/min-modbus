#include "Modbus.h"

char ConvertToHexNibble(byte b)
{
    if (b < 10) return '0' + b;
    else if (b < 16) return b + ('A' - 10);
    else return 0;
}

byte ConvertFromHexNibble(char hexchar)
{
    if (hexchar < '0') return 0xFF; //<48
    else if (hexchar <= '9') return hexchar - '0'; //[48,57]
    else if (hexchar < 'A') return 0xFF; //<65
    else if (hexchar <= 'F') return hexchar - ('A' - 10); //[65,70]
    else return 0xFF;
}

const word CRC_INIT = 0xFFFF;

void ModbusClass::updateCrc(byte b)
{
    const int POLYNOMIAL = 0xa001;
    //X^16+X^15+X^2+1
    for (int j = 0; j <= 7; j++)
    {
        if (((b & 1) ^ (crc & 1)) != 0)
        {
            crc = (crc >> 1) ^ POLYNOMIAL;
        }
        else
        {
            crc = crc >> 1;
        }
        b >>= 1;
    }
}

ModbusClass::ModbusClass()
{
  beforeExecute = 0;
  readRegister = 0;
  writeRegister = 0;
  writeCoil = 0;
  readExceptionStatus = 0;
}

void ModbusClass::begin(ModbusProtocol protocol, byte unitId, long unsigned int baudRate)
{
  _unitId = unitId;
  _protocol = protocol;
  if(_protocol == RTU) Serial.begin(baudRate, SERIAL_8E1);
  else Serial.begin(baudRate, SERIAL_7E2);
  sendindex=MAX_MODBUS_BUFFER_LEN;
  recvindex=MAX_MODBUS_BUFFER_LEN;
  while(!Serial); //Leonardo does not have hardware serial, wait for USB drivers settle
  //crc = CRC_INIT;
}

bool ModbusClass::write(byte c)
{
    if (sendindex == MAX_MODBUS_BUFFER_LEN) return false;
    sendbuffer[sendindex++] = c;
    lrc += c;
    if (_protocol == RTU) updateCrc(c);
    return true;
}

byte ModbusClass::executePdu()
{
  byte fcode = recvbuffer[1];
  if(beforeExecute) 
  {
    byte execresult = beforeExecute(fcode);
    if (execresult) return execresult;
  }
  write(recvbuffer[0]);
  write(fcode);
  if(fcode == MODBUS_FUNC_READ_HOLDING_REGISTERS || fcode == MODBUS_FUNC_READ_INPUT_REGISTER) //ReadHoldingRegisters, ReadInputRegisters
  {
    if (!readRegister) return MODBUS_ERR_ILLEGAL_FUNCTION;
    if(recvindex != 6) return MODBUS_ERR_ILLEGAL_DATA_VALUE;
    word addr = recvbuffer[2];
    addr = (addr << 8) + recvbuffer[3];
    word quantity = recvbuffer[4];
    quantity = (quantity << 8) + recvbuffer[5];
    if(quantity > MAX_MODBUS_REGISTER_COUNT) return MODBUS_ERR_ILLEGAL_DATA_ADDRESS;
    write(quantity << 1);
    while(quantity--)
    {
      byte errorcode = readRegister(addr++);
      if (errorcode) return errorcode;
    }
  }
  else if(fcode == MODBUS_FUNC_WRITE_SINGLE_REGISTER) 
  {
    if(recvindex != 6) return MODBUS_ERR_ILLEGAL_DATA_VALUE;
    word addr = recvbuffer[2];
    addr = (addr << 8) | recvbuffer[3];
    word data = recvbuffer[4];
    data = (data << 8) | recvbuffer[5];
    if (!writeRegister) return MODBUS_ERR_ILLEGAL_FUNCTION;
    for(int8_t j=2; j < 6; j++) write(recvbuffer[j]);
    byte errorcode = writeRegister(addr, data);
    if (errorcode) return errorcode;
  }
  else if(fcode == MODBUS_FUNC_WRITE_MULTIPLE_REGISTERS) 
  {
    if(recvindex < 9) return MODBUS_ERR_ILLEGAL_DATA_VALUE;
    word addr = recvbuffer[2];
    addr = (addr << 8) | recvbuffer[3];
    word quantity = recvbuffer[4];
    quantity = (quantity << 8) + recvbuffer[5];
    if (!writeRegister) return MODBUS_ERR_ILLEGAL_FUNCTION;
    if(quantity > MAX_MODBUS_REGISTER_COUNT) return MODBUS_ERR_ILLEGAL_DATA_ADDRESS;
    if((quantity << 1) != recvbuffer[6] || recvbuffer[6] + 7 != recvindex)return MODBUS_ERR_ILLEGAL_DATA_ADDRESS;
    byte* dataptr = &recvbuffer[7];
    for(int8_t j=2; j < 7; j++) write(recvbuffer[j]);
    for(int8_t j=0; j < quantity; j++)
    {
      word data = *(dataptr++);
      data = (data << 8) | *(dataptr++);
      byte errorcode = writeRegister(addr + j, data);
      if (errorcode) return errorcode;
    }
  }
  else if(fcode == MODBUS_FUNC_WRITE_SINGLE_COIL) 
  {
    if(recvindex != 6) return MODBUS_ERR_ILLEGAL_DATA_VALUE;
    word addr = recvbuffer[2];
    addr = (addr << 8) | recvbuffer[3];
    bool data = recvbuffer[4] != 0; //FF00 comes, we ignore 
    if (!writeCoil) return MODBUS_ERR_ILLEGAL_FUNCTION;
    for(int8_t j=2; j < 6; j++) write(recvbuffer[j]);
    byte errorcode = writeCoil(addr, data);
    if (errorcode) return errorcode;
  }
  else if(fcode == MODBUS_FUNC_READ_EXCEPTION_STATUS)
  {
    if(recvindex != 2) return MODBUS_ERR_ILLEGAL_DATA_VALUE;
    if(!readExceptionStatus) return MODBUS_ERR_ILLEGAL_FUNCTION;
    write(readExceptionStatus());
  }
  else return MODBUS_ERR_ILLEGAL_FUNCTION;
  return 0;
}

void ModbusClass::tickRTU()
{
  crc = CRC_INIT;
  recvindex = 0;
  while (Serial.available() > 0) 
  {
    byte c = Serial.read();
    if (recvindex != MAX_MODBUS_BUFFER_LEN)
    {
      updateCrc(c);
      recvbuffer[recvindex++]=c;
    }
    else crc=1;
    uint16_t start = (uint16_t)micros();
    while(!Serial.available() && ((uint16_t)micros() - start) < 10000); //delay 10 miliseconds
  }
  if(!crc && recvindex > 3)
  {
       recvindex -= 2; 
       if(!recvbuffer[0])
       {
         //Handle Broadcast Command is not implemented, we just ignore
       } 
       else if(_unitId == recvbuffer[0])
       {
         sendindex=0; 
         crc = CRC_INIT;
         byte errorcode = executePdu();
         if(errorcode)
         {
           write(recvbuffer[0]);
           write(recvbuffer[1] | 0x80);
           write(errorcode);
         }
         if(recvbuffer[0]) flushSendBuffer();
       }
  }
}

void ModbusClass::tickASCII()
{
  while (Serial.available() > 0) 
  {
    byte c = Serial.read();
    if(c == ':')
    {
      recvindex = 0;
      lrc=0;
      ishalf = false;
    }
    else if (recvindex != MAX_MODBUS_BUFFER_LEN)
    {
     if (c == '\r')
     {
       recvindex--;
       if (lrc || recvindex < 2) 
         recvindex=MAX_MODBUS_BUFFER_LEN; //pdu too short or checksum error
       else if(!recvbuffer[0])
       {
         //Handle Broadcast Command is not implemented, we just ignore
       } 
       else if(_unitId == recvbuffer[0])
       {
         sendindex=0; 
         lrc=0;
         byte errorcode = executePdu();
         if(errorcode)
         {
           sendindex=0; lrc=0; //clear send buffer
           write(recvbuffer[0]);
           write(recvbuffer[1] | 0x80);
           write(errorcode);
         }
         if(recvbuffer[0]) flushSendBuffer();
       }
      }
      else
      {
        byte nibble = ConvertFromHexNibble(c);
        if (nibble == 0xFF) 
          recvindex=MAX_MODBUS_BUFFER_LEN; //not a hex nibble
        else
        {
          if (ishalf) 
          {
            byte completedbyte = recvbuffer[recvindex] | nibble;
            recvbuffer[recvindex++] =completedbyte;
            lrc += completedbyte;
          }
          else recvbuffer[recvindex] = nibble << 4;
          ishalf = !ishalf;
        }
      }
    }
  }
}

void ModbusClass::tick()
{
  if(_protocol == RTU) tickRTU();
  else tickASCII();
}

void ModbusClass::sendHex(byte b)
{
  Serial.write(ConvertToHexNibble(b >> 4));
  Serial.write(ConvertToHexNibble(b & 0x0F));
}

void ModbusClass::flushSendBuffer()
{
  if (sendindex == MAX_MODBUS_BUFFER_LEN || sendindex < 2) return; //overflow or too short
  if (_protocol == RTU)
  {
    for(int i=0;i<sendindex;i++)Serial.write(sendbuffer[i]);
    Serial.write(crc & 0xFF);
    Serial.write(crc >> 8);
    //crc = CRC_INIT;
  }
  else
  {
    Serial.write(':');
    for(int i=0;i<sendindex;i++)sendHex(sendbuffer[i]);
    lrc = (256-lrc);
    sendHex(lrc);
    Serial.write('\r');
    Serial.write('\n');
  }
}

bool ModbusClass::HandleReadRegisterROM(word start, word addr, const void* ptr, byte byteSize)
{
  if(addr >= start && addr < start + (byteSize >> 1))
  {
    PGM_P romptr = (PGM_P)ptr + addr * 2;
    write(pgm_read_byte(romptr + 1));
    write(pgm_read_byte(romptr));
    return true;
  }
  return false;
}

bool ModbusClass::HandleReadByteRegisterRAM(word start, word addr, const void* ptr, byte byteSize)
{
  if(addr >= start && addr < start + byteSize)
  {
    byte b = *((volatile byte*)ptr + (addr - start));
    write(0);
    write(b);
    return true;
  }
  return false;
}

bool ModbusClass::HandleReadWordRegisterRAM(word start, word addr, const void* ptr, byte byteSize)
{
  if(addr >= start && addr < start + (byteSize >> 1))
  {
    word w = *((volatile word*)ptr + (addr - start)); //already word pointer, no need to multiply by two
    write(w >> 8);
    write(w & 0xFF);
    return true;
  }
  return false;
}

bool ModbusClass::HandleReadByteRegisterEEPROM(word start, word addr, int offset, byte byteSize)
{
  if(addr >= start && addr < start + byteSize)
  {
    write(0);
    write(EEPROM.read(addr - start + offset));
    return true;
  }
  return false;
}

bool ModbusClass::HandleReadWordRegisterEEPROM(word start, word addr, int offset, byte byteSize)
{
  if(addr >= start && addr < start + (byteSize >> 1))
  {
    word eeaddr = offset + (addr - start) * 2;
    write(EEPROM.read(eeaddr));
    write(EEPROM.read(eeaddr + 1));
    return true;
  }
  return false;
}

bool ModbusClass::HandleWriteByteRegisterRAM(word start, word addr, word data, const void* ptr, byte byteSize)
{
  if(addr >= start && addr < start + byteSize)
  {
    volatile byte* bptr = (volatile byte*)ptr + (addr - start);
    *bptr = data & 0xFF;
    return true;
  }
  return false;
}

bool ModbusClass::HandleWriteWordRegisterRAM(word start, word addr, word data, const void* ptr, byte byteSize)
{
  if(addr >= start && addr < start + (byteSize >> 1))
  {
    volatile word* wptr = (volatile word*)ptr + (addr - start); //already word pointer, no need to multiply by two
    *wptr = data;
    return true;
  }
  return false;
}

bool ModbusClass::HandleWriteByteRegisterEEPROM(word start, word addr, word data, int offset, byte byteSize)
{
  if(addr >= start && addr < start + byteSize)
  {
    EEPROM.write(addr - start + offset, data & 0xFF);
    return true;
  }
  return false;
}

bool ModbusClass::HandleWriteWordRegisterEEPROM(word start, word addr, word data, int offset, byte byteSize)
{
  if(addr >= start && addr < start + (byteSize >> 1))
  {
    word eeaddr = offset + (addr - start) * 2;
    EEPROM.write(eeaddr, data & 0xFF);
    EEPROM.write(eeaddr + 1, data >> 8);
    return true;
  }
  return false;
}

#define F_P(x) (reinterpret_cast<const __FlashStringHelper *>(x))

bool ModbusClass::HandleExternalReadFunction(word start, word addr, const void* ptr, byte byteSize)
{
  if(addr >= start && addr < start + (byteSize / sizeof(MODBUS_EXTERNAL_FUNCTION)))
  {
    PGM_P pgmptr = (PGM_P)ptr + (addr - start) * sizeof(MODBUS_EXTERNAL_FUNCTION);
    ModbusExternalFunc func = (ModbusExternalFunc)F_P(pgm_read_word(pgmptr));
    int param = pgm_read_word(pgmptr + sizeof(PGM_P));
    word w = func(true, param, addr, 0);
    write(w >> 8);
    write(w & 0xFF);
    return true;
  }
  return false;
}

bool ModbusClass::HandleExternalWriteFunction(word start, word addr, word data, const void* ptr, byte byteSize)
{
  if(addr >= start && addr < start + (byteSize / sizeof(MODBUS_EXTERNAL_FUNCTION)))
  {
    PGM_P pgmptr = (PGM_P)ptr + (addr - start) * sizeof(MODBUS_EXTERNAL_FUNCTION);
    ModbusExternalFunc func = (ModbusExternalFunc)F_P(pgm_read_word(pgmptr));
    int param = pgm_read_word(pgmptr + sizeof(PGM_P));
    word dummy = func(false, param, addr, data);
    return true;
  }
  return false;
}

ModbusClass Modbus; //this one creates an instance
