#include "loraE32.h"


void loraE32Class::setup( ) {
  // seting config baude
  LORA_SERIAL.end();
  delay(200);
  LORA_SERIAL.begin(9600);
  delay(200);

  pinMode(pinM0, OUTPUT);
  pinMode(pinM1, OUTPUT);
  pinMode(pinAUX, INPUT);
  delay(200);
  

  enterConfigMode();
  delay(200);
  ST_SERIAL.println("CONFIG READ ");
  readRegs(0x00, 0x0B); // config registers 
  ST_SERIAL.println("Product info READ ");
  readRegs(0x80, 0x07); // config registers 
  
  ST_SERIAL.println("Product info READ AT ");
  String dev = loraSendAT("AT+DEVTYPE=?",200);
  ST_SERIAL.println(dev);     // expect "DEVTYPE=E22-900T22S" (or similar)

  String fw  = loraSendAT("AT+FWCODE=?",200);
  ST_SERIAL.println(fw);      // expect "FWCODE=7453-0-23" (or similar)

  // --- set UART baud to 115200 (REG0=0xE2) ---
  uint8_t reg0 = 0xE2;
  bool ok0 = writeRegs(0x03, &reg0, 1, true);   // save = true

  // --- set packet length to 32 bytes ---
  uint8_t reg1 = 0xC0;                 // 32-byte packet length
  bool ok1 = writeRegs(0x04, &reg1, 1, true);  // save=true


  ST_SERIAL.print("Write REG0 ok: "); ST_SERIAL.println(ok0);
  ST_SERIAL.print("Write REG1 ok: "); ST_SERIAL.println(ok1);

  ST_SERIAL.println(loraSendAT("AT+UAUX=1", 200));  // enable RF busy on AUX

  ST_SERIAL.println(" config ULORAM");
  ST_SERIAL.println(loraSendAT("AT+ULORAM=?", 200));  // verify (should print AT+UAUX=1)
  ST_SERIAL.println(loraSendAT("AT+UAUX=?", 200));  // verify (should print AT+UAUX=1)
    ST_SERIAL.println(loraSendAT("AT+URXT=?", 200));  // verify (should print AT+UAUX=1)
  // verify
  readRegs(0x00, 0x0B);
  enterNormalMode();
  delay(50);

  LORA_SERIAL.end();
  delay(10);
  LORA_SERIAL.begin(115200);   // now normal mode UART is 115200
} 

void loraE32Class:: readRegs(uint8_t start, uint8_t len) {
  uint8_t cmd[3] = {0xC1, start, len};
  while (LORA_SERIAL.available()) LORA_SERIAL.read(); // flush
  LORA_SERIAL.write(cmd, 3);

  const uint8_t need = 3 + len;
  uint8_t buf[32];
  uint8_t idx = 0;
  unsigned long t0 = millis();

  while (idx < need && (millis() - t0) < 500) {
    if (LORA_SERIAL.available()) buf[idx++] = LORA_SERIAL.read();
  }

  ST_SERIAL.print("Got "); ST_SERIAL.print(idx); ST_SERIAL.println(" bytes:");
  for (uint8_t i = 0; i < idx; i++) {
    if (buf[i] < 0x10) ST_SERIAL.print('0');
    ST_SERIAL.print(buf[i], HEX); ST_SERIAL.print(' ');
  }
  ST_SERIAL.println();
}

String loraE32Class:: loraSendAT(const char* cmd, uint16_t timeout_ms) {
  // clear old bytes
  while (LORA_SERIAL.available()) (void)LORA_SERIAL.read();

  // Send command (no CRLF first; works on all versions per manual notes)
  LORA_SERIAL.print(cmd);

  // If nothing comes back quickly, add CRLF (helps on some setups)
  unsigned long t0 = millis();
  while (!LORA_SERIAL.available() && (millis() - t0) < 30) {}
  if (!LORA_SERIAL.available()) {
    LORA_SERIAL.print("\r\n");
  }

  // Read response until it goes idle for timeout_ms
  String resp;
  t0 = millis();
  while ((millis() - t0) < timeout_ms) {
    while (LORA_SERIAL.available()) {
      char c = (char)LORA_SERIAL.read();
      resp += c;
      t0 = millis(); // extend while data keeps coming
    }
  }

  resp.trim();
  return resp;
}


void loraE32Class::enterConfigMode() {
  digitalWrite(pinM0, LOW);
  digitalWrite(pinM1, HIGH);
}

void loraE32Class::enterNormalMode() {
  digitalWrite(pinM0, LOW);
  digitalWrite(pinM1, LOW);
}

uint8_t loraE32Class::hexPairToByte(char high, char low) {
  auto toNibble = [](char c) -> uint8_t {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    return 0;
  };
  return (toNibble(high) << 4) | toNibble(low);
}

void loraE32Class::sendConfigBytes(const uint8_t* config) {
  for (int i = 0; i < 6; i++) {
    LORA_SERIAL.write(config[i]);
  }
}

bool loraE32Class::writeRegs(uint8_t start, const uint8_t* data, uint8_t len, bool save)
{
  // Must be in config mode (M1=1, M0=0) and LORA_SERIAL at 9600 8N1
  // Command byte: C0=save, C2=temporary
  const uint8_t cmd = save ? 0xC0 : 0xC2;

  // Clear RX junk
  while (LORA_SERIAL.available()) (void)LORA_SERIAL.read();

  // Build and send frame: [cmd][start][len][data...]
  LORA_SERIAL.write(cmd);
  LORA_SERIAL.write(start);
  LORA_SERIAL.write(len);
  LORA_SERIAL.write(data, len);

  // Expect reply: [C1][start][len][data...]
  const uint8_t need = 3 + len;
  uint8_t buf[64];
  uint8_t idx = 0;
  unsigned long t0 = millis();

  while (idx < need && (millis() - t0) < 300) {
    if (LORA_SERIAL.available()) buf[idx++] = (uint8_t)LORA_SERIAL.read();
  }

  if (idx != need) return false;
  if (buf[0] != 0xC1 || buf[1] != start || buf[2] != len) return false;
  for (uint8_t i = 0; i < len; i++) {
    if (buf[3 + i] != data[i]) return false;
  }
  return true;
}

bool loraE32Class::sendDummyPacket32(uint8_t startByte)
{
  // This must be called in NORMAL mode (M1=0, M0=0) with LORA_SERIAL already begun
  // at the module's configured UART baud (e.g. 115200 if you changed REG0).

  uint8_t buf[32];
  for (uint8_t i = 0; i < 32; i++) {
    buf[i] = (uint8_t)(startByte + i);   // 00..1F, or choose any pattern you like
  }

  size_t n = LORA_SERIAL.write(buf, sizeof(buf));
  LORA_SERIAL.flush(); // wait until UART TX buffer is fully sent

  return (n == sizeof(buf));
}
bool loraE32Class::sendDummyPacket3(uint8_t b0, uint8_t b1, uint8_t b2)
{
  // Call in NORMAL mode (M1=0,M0=0) with LORA_SERIAL already begun at normal UART baud.
  uint8_t buf[3] = { b0, b1, b2 };

  size_t n = LORA_SERIAL.write(buf, sizeof(buf));
  LORA_SERIAL.flush();   // ensure bytes are physically sent out UART

  return (n == sizeof(buf));
}


bool loraE32Class::sendDummyPacket5(uint8_t b0, uint8_t b1, uint8_t b2, uint8_t b3, uint8_t b4)
{
  // Call in NORMAL mode (M1=0,M0=0) with LORA_SERIAL already begun at normal UART baud.
  uint32_t t1 = micros();
  uint8_t buf[5] = { b0, b1, b2,b3,b4 };

  size_t n = LORA_SERIAL.write(buf, sizeof(buf));
  // Give it a moment to hit frame-break and start RF (optional but helps)
  delay(1);
  // If UAUX=1, AUX should go LOW during RF TX.
  // Wait for TX start (AUX low), then TX end (AUX high).
  bool sawLow  = waitAUX(LOW, 2000);     // start of RF (or busy)
  bool backHigh = waitAUX(HIGH, 2000);  // end of RF
  ST_SERIAL.print("AUX sawLow="); ST_SERIAL.println(sawLow);
  ST_SERIAL.print(" backHigh="); ST_SERIAL.println(backHigh);
  uint32_t t2 = micros();
  uint32_t del = t2-t1;
  ST_SERIAL.println(" TOA (AUX) ::: "+String(del));
  // halt til aux pin is ready ; 
  return (n == sizeof(buf));
}

bool loraE32Class::transmit_signal(int base_id,int index_id,int cam_id , int command_id){

  uint8_t byte_0 = static_cast<uint8_t>(255) ; // start signal 
  uint8_t byte_1 = static_cast<uint8_t>(base_id) ; // base id ( 1 - 4 )
  uint8_t byte_2 = static_cast<uint8_t>(index_id) ; // index id ( 1 -200 ) 
  uint8_t byte_3 = static_cast<uint8_t>(cam_id) ; // cam_id ( 1- 200 )
  uint8_t byte_4 = static_cast<uint8_t>(command_id) ; // command id ( 1-10)

      return sendDummyPacket5(byte_0,  byte_1,  byte_2,  byte_3,  byte_4);
}

bool loraE32Class::sendDummyPacket6(uint8_t b0, uint8_t b1, uint8_t b2, uint8_t b3, uint8_t b4, uint8_t b5)
{
  // Call in NORMAL mode (M1=0,M0=0) with LORA_SERIAL already begun at normal UART baud.
  uint32_t t1 = micros();
  uint8_t buf[6] = { b0, b1, b2, b3, b4, b5 };

  size_t n = LORA_SERIAL.write(buf, sizeof(buf));
  delay(1);

  bool sawLow   = waitAUX(LOW,  2000);
  bool backHigh = waitAUX(HIGH, 2000);

  ST_SERIAL.print("AUX sawLow=");   ST_SERIAL.println(sawLow);
  ST_SERIAL.print(" backHigh=");   ST_SERIAL.println(backHigh);

  uint32_t t2 = micros();
  ST_SERIAL.println(" TOA (AUX) ::: " + String(t2 - t1));

  return (n == sizeof(buf));
}

// index_id: 1..411 (fits in 9 bits)
// Encoded as 2 bytes, little-endian: low byte first, then high byte.
bool loraE32Class::transmit_signal_v2(int base_id, int index_id, int cam_id, int command_id)
{
  if (index_id < 0) index_id = 0;
  if (index_id > 65535) index_id = 65535; // safety clamp (not strictly needed for 411)

  uint8_t byte_0 = 255;                         // start signal
  uint8_t byte_1 = static_cast<uint8_t>(base_id);
  uint8_t idx_lo = static_cast<uint8_t>(index_id & 0xFF);
  uint8_t idx_hi = static_cast<uint8_t>((index_id >> 8) & 0xFF);
  uint8_t byte_4 = static_cast<uint8_t>(cam_id);
  uint8_t byte_5 = static_cast<uint8_t>(command_id);

  return sendDummyPacket6(byte_0, byte_1, idx_lo, idx_hi, byte_4, byte_5);
}

bool loraE32Class::waitAUX(int level, uint32_t timeout_ms)
{
  uint32_t t0 = millis();
  while ((millis() - t0) < timeout_ms) {
    if (digitalRead(pinAUX) == level) return true;
  }
  return false;
}

bool loraE32Class::receiveDummyPacket32(uint8_t expectedStart, uint16_t timeout_ms)
{
  // Call in NORMAL mode (M1=0,M0=0) with LORA_SERIAL at the module's normal UART baud.
  // Assumes "append RSSI" is OFF (REG3 bit7 = 0). If it's ON, you'll see 33 bytes.

  uint8_t buf[32];

  // Optional: flush old bytes so we sync cleanly
  //while (LORA_SERIAL.available()) (void)LORA_SERIAL.read();

  // 1) Find the first byte (sync on expectedStart)
  unsigned long t0 = millis();
  bool gotStart = false;
  while ((millis() - t0) < timeout_ms) {
    if (LORA_SERIAL.available()) {
      uint8_t b = (uint8_t)LORA_SERIAL.read();
      if (b == expectedStart) {
        buf[0] = b;
        gotStart = true;
        break;
      }
    }
  }
  if (!gotStart) return false;

  // 2) Read remaining 31 bytes; use "idle timeout" (reset timer on each received byte)
  uint8_t idx = 1;
  unsigned long lastRx = millis();
  while (idx < 32 && (millis() - lastRx) < timeout_ms) {
    if (LORA_SERIAL.available()) {
      buf[idx++] = (uint8_t)LORA_SERIAL.read();
      lastRx = millis();
    }
  }
  if (idx != 32) return false;

  // 3) Validate pattern expectedStart..expectedStart+31
  for (uint8_t i = 0; i < 32; i++) {
    if (buf[i] != (uint8_t)(expectedStart + i)) {
      return false;
    }
  }

  // Optional debug print
  ST_SERIAL.println("Got valid 32-byte dummy packet:");
  for (uint8_t i = 0; i < 32; i++) {
    if (buf[i] < 0x10) ST_SERIAL.print('0');
    ST_SERIAL.print(buf[i], HEX);
    ST_SERIAL.print(' ');
  }
  ST_SERIAL.println();

  return true;
}

void loraE32Class::sleepMode()
{
  // Make sure any outgoing UART bytes are pushed out before sleeping
  LORA_SERIAL.flush();

  // Mode 3: Deep Sleep (M1=1, M0=1)
  digitalWrite(pinM0, HIGH);
  digitalWrite(pinM1, HIGH);

  // Mode switching time ~9-11ms; give margin since we're not using AUX
  delay(15);
}

void loraE32Class::wakeNormalMode()
{
  // Mode 0: Transmission/Transparent (M1=0, M0=0)
  digitalWrite(pinM0, LOW);
  digitalWrite(pinM1, LOW);

  // Mode switching time ~9-11ms; give margin
  delay(15);

  // Re-init UART for normal mode baud (you configured REG0 to 115200)
  LORA_SERIAL.end();
  delay(10);
  LORA_SERIAL.begin(115200);
}


bool loraE32Class::receivePacket5StartFF(uint16_t timeout_ms)
{


  uint8_t buf[5];

  // 1) Find first byte == 0xFF
  unsigned long t0 = millis();
  bool gotStart = false;
  while ((millis() - t0) < timeout_ms) {
    if (LORA_SERIAL.available()) {
      uint8_t b = (uint8_t)LORA_SERIAL.read();
      ST_SERIAL.println(b);
      if (b == 0xFF) {
       
        buf[0] = b;
        gotStart = true;
        break;
      }
    }
  }
  if (!gotStart) return false;

  // 2) Read remaining 4 bytes (idle timeout resets on each byte)
  uint8_t idx = 1;
  unsigned long lastRx = millis();
  while (idx < 5 && (millis() - lastRx) < timeout_ms) {
    if (LORA_SERIAL.available()) {
      buf[idx++] = (uint8_t)LORA_SERIAL.read();
      lastRx = millis();
    }
  }
  if (idx != 5) return false;

  // Optional: print the 5 bytes
  ST_SERIAL.print("Got 5 bytes: ");
  for (uint8_t i = 0; i < 5; i++) {
    if (buf[i] < 0x10) ST_SERIAL.print('0');
    ST_SERIAL.print(buf[i], HEX);
    ST_SERIAL.print(' ');
  }
  ST_SERIAL.println();
  return true;
}

bool loraE32Class::transmit_signal_v3(int base_id, int index_id, int cam_id, int command_id)
{
  if (index_id < 0) index_id = 0;
  if (index_id > 65535) index_id = 65535;

  uint8_t start_0 = 0xFF;
  uint8_t start_1 = 0xFF;

  uint8_t base   = static_cast<uint8_t>(base_id);
  uint8_t idx_lo = static_cast<uint8_t>(index_id & 0xFF);
  uint8_t idx_hi = static_cast<uint8_t>((index_id >> 8) & 0xFF);
  uint8_t cam    = static_cast<uint8_t>(cam_id);
  uint8_t cmd    = static_cast<uint8_t>(command_id);

  // Packet: FF FF base idx_lo idx_hi cam cmd  (7 bytes)
  return sendDummyPacket7(start_0, start_1, base, idx_lo, idx_hi, cam, cmd);
}

bool loraE32Class::sendDummyPacket7(uint8_t b0, uint8_t b1, uint8_t b2, uint8_t b3, uint8_t b4, uint8_t b5, uint8_t b6)
{
  // Call in NORMAL mode (M1=0,M0=0) with LORA_SERIAL already begun at normal UART baud.
  uint32_t t1 = micros();
  uint8_t buf[7] = { b0, b1, b2, b3, b4, b5, b6 };

  size_t n = LORA_SERIAL.write(buf, sizeof(buf));
  delay(1);

  bool sawLow   = waitAUX(LOW,  2000);
  bool backHigh = waitAUX(HIGH, 2000);

  ST_SERIAL.print("AUX sawLow=");   ST_SERIAL.println(sawLow);
  ST_SERIAL.print(" backHigh=");    ST_SERIAL.println(backHigh);

  uint32_t t2 = micros();
  ST_SERIAL.println(" TOA (AUX) ::: " + String(t2 - t1));

  return (n == sizeof(buf));
}

// Expects packet format (8 bytes):
// FF FF base_id cam_id idx_lo idx_hi bat_life pi_on
bool loraE32Class::receivePacket8StartFEFE(uint16_t timeout_ms, int expected_cam_id)
{
  uint8_t buf[8];
  unsigned long t0 = millis();
  
  // Keep searching for packets until we find the right one OR timeout
  while ((millis() - t0) < timeout_ms) {
    
    // 1) Find start sequence: 0xFE 0xFE
    bool gotStart = false;
    uint8_t prev = 0;
    
    while ((millis() - t0) < timeout_ms) {
      if (LORA_SERIAL.available()) {
        uint8_t b = (uint8_t)LORA_SERIAL.read();
        
        if (prev == 0xFE && b == 0xFE) {
          buf[0] = 0xFE;
          buf[1] = 0xFE;
          gotStart = true;
          break;
        }
        prev = b;
      }
    }
    
    if (!gotStart) return false;  // timeout before finding any FEFE start
    
    // 2) Read remaining 6 bytes
    uint8_t idx = 2;
    unsigned long lastRx = millis();
    
    while (idx < 8 && (millis() - lastRx) < timeout_ms) {
      if (LORA_SERIAL.available()) {
        buf[idx++] = (uint8_t)LORA_SERIAL.read();
        lastRx = millis();
      }
    }
    
    if (idx != 8) return false;  // incomplete packet
    
    // 3) Parse cam_id from buf[3]
    int received_cam_id = (int)buf[3];
    
    // 4) Check if this is the packet we're looking for
    if (received_cam_id == expected_cam_id) {
      // SUCCESS! This is the right packet
      ST_SERIAL.print("Got 8 bytes: ");
      for (uint8_t i = 0; i < 8; i++) {
        if (buf[i] < 0x10) ST_SERIAL.print('0');
        ST_SERIAL.print(buf[i], HEX);
        ST_SERIAL.print(' ');
      }
      ST_SERIAL.println();
      
      // Parse the packet
      LAST_R_CAM_ID = received_cam_id;
      
      if (TAKE_PICTURE_MODE == true) {
        LAST_R_CAM_TP = (int)(buf[7]);
        LAST_R_CAM_STATUS = 1;
      } else {
        LAST_R_CAM_STATUS = (int)(buf[7]);
      }
      
      LAST_R_CAM_VOLTAGE_P = (int)(buf[6]);
      
      return true;
      
    } else {
      // Wrong packet - discard it and keep searching
      ST_SERIAL.print("Discarded wrong cam_id: ");
      ST_SERIAL.print(received_cam_id);
      ST_SERIAL.print(" (expected ");
      ST_SERIAL.print(expected_cam_id);
      ST_SERIAL.println(")");
      
      // Loop continues, will search for next FEFE packet
    }
  }
  
  // Timeout - never found the expected cam_id
  return false;
}



bool loraE32Class::receivePacket8StartFEFE_old(uint16_t timeout_ms)
{
  uint8_t buf[8];

  // 1) Find start sequence: 0xFF 0xFF
  unsigned long t0 = millis();
  bool gotStart = false;
  uint8_t prev = 0;

  while ((millis() - t0) < timeout_ms) {
    if (LORA_SERIAL.available()) {
      uint8_t b = (uint8_t)LORA_SERIAL.read();

      // Optional debug:
      // ST_SERIAL.println(b);

      if (prev == 0xFE && b == 0xFE) {
        buf[0] = 0xFE;
        buf[1] = 0xFE;
        gotStart = true;
        break;
      }
      prev = b;
    }
  }
  if (!gotStart) return false;

  // 2) Read remaining 6 bytes (idle timeout resets on each byte)
  uint8_t idx = 2;
  unsigned long lastRx = millis();

  while (idx < 8 && (millis() - lastRx) < timeout_ms) {
    if (LORA_SERIAL.available()) {
      buf[idx++] = (uint8_t)LORA_SERIAL.read();
      lastRx = millis();
    }
  }
  if (idx != 8) return false;

  // Optional: print the 8 bytes
  ST_SERIAL.print("Got 8 bytes: ");
  for (uint8_t i = 0; i < 8; i++) {
    if (buf[i] < 0x10) ST_SERIAL.print('0');
    ST_SERIAL.print(buf[i], HEX);
    ST_SERIAL.print(' ');
  }
  ST_SERIAL.println();

  // If you have a parser for this packet, call it here:
  // parseReportCam8(buf);
  // dum parsing 
  LAST_R_CAM_ID = (int)(buf[3]);
  if(TAKE_PICTURE_MODE==true){
  LAST_R_CAM_TP =(int)(buf[7]);
  LAST_R_CAM_STATUS = 1;//(int)(buf[1]); // this 
  }else{
  LAST_R_CAM_STATUS = (int)(buf[7]); // this 
  }
 
  LAST_R_CAM_VOLTAGE_P = (int)(buf[6]);
  return true;
}


// Packet layout (20 bytes):
// [0]  0xFF
// [1]  0xFF
// [2]  base            (uint8)
// [3]  index_lo        (uint8)
// [4]  index_hi        (uint8)
// [5]  cam             (uint8)
// [6]  cmd             (uint8)
// [7]  year_yy         (uint8)   0..99  (2026 -> 26)
// [8]  month           (uint8)   1..12
// [9]  day             (uint8)   1..31
// [10] hr              (uint8)   0..23
// [11] min             (uint8)   0..59
// [12] lat_sign        (uint8)   0 = +, 1 = -
// [13] lat_mag_lo      (uint8)   abs(lat)*10000, clamped 0..900000, 3 bytes LE
// [14] lat_mag_mid     (uint8)
// [15] lat_mag_hi      (uint8)
// [16] lon_sign        (uint8)   0 = +, 1 = -
// [17] lon_mag_lo      (uint8)   abs(lon)*10000, clamped 0..1800000, 3 bytes LE
// [18] lon_mag_mid     (uint8)
// [19] lon_mag_hi      (uint8)

static inline int clamp_int(int v, int lo, int hi)
{
  if (v < lo) return lo;
  if (v > hi) return hi;
  return v;
}

static inline uint32_t clamp_u32(uint32_t v, uint32_t lo, uint32_t hi)
{
  if (v < lo) return lo;
  if (v > hi) return hi;
  return v;
}

bool loraE32Class::transmit_signal_v4(int base_id, int index_id, int cam_id, int command_id,
                                      int year, int month, int day, int hr, int min,
                                      float latitude, float longditude)
{
  // Clamp fields
  base_id    = clamp_int(base_id, 0, 255);
  cam_id     = clamp_int(cam_id, 0, 255);
  command_id = clamp_int(command_id, 0, 255);
  index_id   = clamp_int(index_id, 0, 65535);

  // Year as 2 digits (2026 -> 26). If caller passes 2026, reduce to 26.
  if (year >= 100) year = year % 100;
  year  = clamp_int(year, 0, 99);

  month = clamp_int(month, 1, 12);
  day   = clamp_int(day, 1, 31);
  hr    = clamp_int(hr, 0, 23);
  min   = clamp_int(min, 0, 59);

  // Latitude encoding: sign byte + 3-byte magnitude in 1e-4 degrees
  uint8_t lat_sign = (latitude < 0.0f) ? 1 : 0;
  float lat_abs = (latitude < 0.0f) ? -latitude : latitude;
  if (lat_abs > 90.0f) lat_abs = 90.0f;

  uint32_t lat_mag = (uint32_t)lroundf(lat_abs * 10000.0f); // 0..900000
  lat_mag = clamp_u32(lat_mag, 0u, 900000u);

  // Longitude encoding: sign byte + 3-byte magnitude in 1e-4 degrees
  uint8_t lon_sign = (longditude < 0.0f) ? 1 : 0;
  float lon_abs = (longditude < 0.0f) ? -longditude : longditude;
  if (lon_abs > 180.0f) lon_abs = 180.0f;

  uint32_t lon_mag = (uint32_t)lroundf(lon_abs * 10000.0f); // 0..1800000
  lon_mag = clamp_u32(lon_mag, 0u, 1800000u);

  uint8_t pkt[20];
  size_t i = 0;

  pkt[i++] = 0xFF;
  pkt[i++] = 0xFF;

  pkt[i++] = (uint8_t)base_id;
  pkt[i++] = (uint8_t)(index_id & 0xFF);
  pkt[i++] = (uint8_t)((index_id >> 8) & 0xFF);
  pkt[i++] = (uint8_t)cam_id;
  pkt[i++] = (uint8_t)command_id;

  pkt[i++] = (uint8_t)year;
  pkt[i++] = (uint8_t)month;
  pkt[i++] = (uint8_t)day;
  pkt[i++] = (uint8_t)hr;
  pkt[i++] = (uint8_t)min;

  pkt[i++] = lat_sign;
  pkt[i++] = (uint8_t)(lat_mag & 0xFF);
  pkt[i++] = (uint8_t)((lat_mag >> 8) & 0xFF);
  pkt[i++] = (uint8_t)((lat_mag >> 16) & 0xFF);

  pkt[i++] = lon_sign;
  pkt[i++] = (uint8_t)(lon_mag & 0xFF);
  pkt[i++] = (uint8_t)((lon_mag >> 8) & 0xFF);
  pkt[i++] = (uint8_t)((lon_mag >> 16) & 0xFF);

  // Send (implement to match your transport; see previous note)
  return sendDummyPacket20(pkt);
}

bool loraE32Class::sendDummyPacket20(const uint8_t* buf)
{
  // Same behavior as sendDummyPacket7, just fixed length = 20.
  // Call in NORMAL mode (M1=0,M0=0) with LORA_SERIAL already begun at normal UART baud.
  uint32_t t1 = micros();

  size_t n = LORA_SERIAL.write(buf, 20);
  delay(1);

  bool sawLow   = waitAUX(LOW,  2000);
  bool backHigh = waitAUX(HIGH, 2000);

  ST_SERIAL.print("AUX sawLow="); ST_SERIAL.println(sawLow);
  ST_SERIAL.print(" backHigh="); ST_SERIAL.println(backHigh);

  uint32_t t2 = micros();
  ST_SERIAL.println(" TOA (AUX) ::: " + String(t2 - t1));

  return (n == 20);
}



bool loraE32Class::listenForOtherBeacon(uint16_t timeout_ms)
{
  uint8_t buf[7];

  // 1) Find start sequence: 0xFF 0xFF
  unsigned long t0 = millis();
  bool gotStart = false;
  uint8_t prev = 0;

  while ((millis() - t0) < timeout_ms) {
    if (LORA_SERIAL.available()) {
      uint8_t b = (uint8_t)LORA_SERIAL.read();

      if (prev == 0xFF && b == 0xFF) {
        // We just matched ... FF FF
        // beacon_pick_up_time = micros();   // keep as-is or adjust if you want
        buf[0] = 0xFF;
        buf[1] = 0xFF;
        gotStart = true;
        break;
      }
      prev = b;
    }
  }
  if (!gotStart) return false;

  // 2) Read remaining 5 bytes (idle timeout resets on each byte)
  uint8_t idx = 2;
  unsigned long lastRx = millis();
  while (idx < 7 && (millis() - lastRx) < timeout_ms) {
    if (LORA_SERIAL.available()) {
      buf[idx++] = (uint8_t)LORA_SERIAL.read();
      lastRx = millis();
    }
  }
  if (idx != 7) return false;

  // Optional: print the 7 bytes
  ST_SERIAL.print("Got 7 bytes: ");
  for (uint8_t i = 0; i < 7; i++) {
    if (buf[i] < 0x10) ST_SERIAL.print('0');
    ST_SERIAL.print(buf[i], HEX);
    ST_SERIAL.print(' ');
  }
  ST_SERIAL.println();

  // we dont want parsing just LOCK OUT TRUE 
  LOCKOUT = true;
  return true;
}



bool loraE32Class::listenForOtherCAMS(uint16_t timeout_ms)
{
  uint8_t buf[8];

  // 1) Find start sequence: 0xFF 0xFF
  unsigned long t0 = millis();
  bool gotStart = false;
  uint8_t prev = 0;

  while ((millis() - t0) < timeout_ms) {
    if (LORA_SERIAL.available()) {
      uint8_t b = (uint8_t)LORA_SERIAL.read();

      // Optional debug:
      // ST_SERIAL.println(b);

      if (prev == 0xFE && b == 0xFE) {
        buf[0] = 0xFE;
        buf[1] = 0xFE;
        gotStart = true;
        break;
      }
      prev = b;
    }
  }
  if (!gotStart) return false;

  // 2) Read remaining 6 bytes (idle timeout resets on each byte)
  uint8_t idx = 2;
  unsigned long lastRx = millis();

  while (idx < 8 && (millis() - lastRx) < timeout_ms) {
    if (LORA_SERIAL.available()) {
      buf[idx++] = (uint8_t)LORA_SERIAL.read();
      lastRx = millis();
    }
  }
  if (idx != 8) return false;

  LOCKOUT=true;
  return true;
}


bool loraE32Class::sniffAnyCamOrBeacon(uint16_t window_ms)
{
  const uint32_t t0 = millis();
  uint8_t prev = 0;

  while ((uint32_t)(millis() - t0) < window_ms) {
    while (LORA_SERIAL.available()) {
      uint8_t b = (uint8_t)LORA_SERIAL.read();

      // Lock out as soon as we see either start sequence
      if ((prev == 0xFF && b == 0xFF) || (prev == 0xFE && b == 0xFE)) {
        LOCKOUT = true;
        return true;
      }
      prev = b;
    }
  }
  return false;
}


bool loraE32Class::sniffAnyCamOrBeacon_v2(uint16_t window_ms)
{
  const uint32_t t0 = millis();
  uint8_t prev = 0;

  while ((uint32_t)(millis() - t0) < window_ms) {
    while (LORA_SERIAL.available()) {
      uint8_t b = (uint8_t)LORA_SERIAL.read();

      // Base station packet start => always lock out
      if (prev == 0xFF && b == 0xFF) {
        LOCKOUT = true;
        return true;
      }

      // Slave packet start => read base ID byte and lock out if it's NOT ours
      if (prev == 0xFE && b == 0xFE) {
        // wait for the base-id byte within the same window
        while (!LORA_SERIAL.available()) {
          if ((uint32_t)(millis() - t0) >= window_ms) return false;
        }

        uint8_t seenBaseId = (uint8_t)LORA_SERIAL.read();

        if (seenBaseId != (uint8_t)BASE_ID) {
          LOCKOUT = true;
          return true;
        }

        // It's our base ID -> do NOT lock out; keep scanning
        prev = seenBaseId;
        continue;
      }

      prev = b;
    }
  }

  return false;
}
