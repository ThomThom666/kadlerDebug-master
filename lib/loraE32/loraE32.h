#ifndef LORAE32_H
#define LORAE32_H

#include <Arduino.h>
#include "globals.h"
class loraE32Class {
public:


  void setup();
  bool send(const String& data);
  void changeFreq(const char* hexConfig);
  void readRegs(uint8_t start, uint8_t len);
  String loraSendAT(const char* cmd, uint16_t timeout_ms);
  bool writeRegs(uint8_t start, const uint8_t* data, uint8_t len, bool save);
  bool sendDummyPacket32(uint8_t startByte);
  bool receiveDummyPacket32(uint8_t expectedStart, uint16_t timeout_ms);
  void sleepMode();          // M1=1, M0=1
  void wakeNormalMode();     // M1=0, M0=0, restart UART at 115200
  String receive();
  bool sendDummyPacket3(uint8_t b0, uint8_t b1, uint8_t b2);
  bool sendDummyPacket5(uint8_t b0, uint8_t b1, uint8_t b2, uint8_t b3, uint8_t b4);
  bool transmit_signal(int base_id,int index_id,int cam_id , int command_id);
  bool waitAUX(int level, uint32_t timeout_ms);
  bool endDummyPacket6(uint8_t b0, uint8_t b1, uint8_t b2, uint8_t b3, uint8_t b4, uint8_t b5);
  bool transmit_signal_v2(int base_id, int index_id, int cam_id, int command_id);
  bool sendDummyPacket6(uint8_t b0, uint8_t b1, uint8_t b2, uint8_t b3, uint8_t b4, uint8_t b5);
  bool doneChange =false;
  bool receivePacket5StartFF(uint16_t timeout_ms);
  bool transmit_signal_v3(int base_id, int index_id, int cam_id, int command_id);
  bool sendDummyPacket7(uint8_t b0, uint8_t b1, uint8_t b2, uint8_t b3, uint8_t b4, uint8_t b5, uint8_t b6);
  bool receivePacket8StartFEFE(uint16_t timeout_ms, int expected_cam_id);
    bool receivePacket8StartFEFE_old(uint16_t timeout_ms);
  bool transmit_signal_v4(int base_id, int index_id, int cam_id, int command_id , int year , int month , int day , int hr , int min , float latitude , float longditude);
  bool sendDummyPacket20(const uint8_t* buf);

  bool listenForOtherBeacon(uint16_t timeout_ms);
  bool listenForOtherCAMS(uint16_t timeout_ms);
  bool sniffAnyCamOrBeacon(uint16_t window_ms);
  bool sniffAnyCamOrBeacon_v2(uint16_t window_ms);
private:

  uint32_t pinM0 = PA5;
  uint32_t pinM1 = PA4;

  uint32_t pinAUX = PA3; // i should be pa3 in final set up , but im pa8 onboard 
  //uint32_t pinAUX = PA8; // i should be pa3 in final set up , but im pa8 onboard 
  const char hexConfig[13] = "C000003A1744"; // not tru find defual in data sheet :: C000003A1744
  void enterConfigMode();
  void enterNormalMode();
  
  void sendConfigBytes(const uint8_t* config);


  uint8_t hexPairToByte(char high, char low);
  uint32_t getBaudFromSPED(uint8_t spedByte);
  void readAndPrintConfig();
};

#endif
