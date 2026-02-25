#include "globals.h"
// software clock parameter
float SAMPLERATE = 2;
uint32_t last_clock_delta =0;

float loop_tracker = 0;

uint32_t test_var = 2;

//HardwareSerial ST_SERIAL(PA3, PA2);   // (N-BOARD) Serial communication via ST-Link (debug)
HardwareSerial ST_SERIAL(PC7, PC6);   // ((CM5-print) Serial communication via ST-Link (debug))
HardwareSerial LORA_SERIAL(PA1, PA0);   // (N-BOARD) Serial communication via ST-Link (debug)
HardwareSerial PI_SERIAL(USART1);   // (N-BOARD) Serial communication via ST-Link (debug)
String LAST_COMMAND = "null";

void setup_serials(){
    ST_SERIAL.begin(115200);
    delay(200);
    LORA_SERIAL.begin(115200);
    delay(200);
    PI_SERIAL.begin(115200);
    delay(200);
}

// system stuff 
int LOCKOUT=0;
int INDEX =1; // goes to 200 * 2 ( cams + breaks ) + 1 for beacon // 401 i alt 
int INDEX_CAMS=1;

int BASE_ID = 0; // prog1 = 1, prog2 =2,  base1 =3, base2 = 4,
int ACTIVE_CAM_ID = 0;
int COMMAND_ID = 0; 

bool TAKE_PICTURE_MODE = false;
int BREAKFLIPPER=0;

int LAST_R_CAM_ID = 0;
int LAST_R_CAM_STATUS = 0;
int LAST_R_CAM_VOLTAGE_P=0;
int LAST_R_CAM_TP=0;

// gps and time 
int b_year = 0;
int b_mon = 0;
int b_day = 0;
int b_hr = 0;
int b_min = 0; 
bool gps_valid = true;
float b_long = 0;
float b_lad = 0;

// i listen on cam slots i command on breaks 

bool GOTAREPORT =false;