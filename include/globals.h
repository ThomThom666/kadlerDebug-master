#pragma once
#include <Arduino.h>

extern float  SAMPLERATE ; // first and formost , this is time keep 
extern uint32_t last_clock_delta; // im telling the proces time , if i excedes 1/samplerate , the system is stalling 
extern float  loop_tracker;
extern float  f_t ;
// target var 
extern float ax_raw ; // axelerometer read x 
extern float ay_raw ; // axelerometer read y 

extern float ax ; // iq demodulated x at target freq . 
extern float ay ; // iq demodulated y at target freq . 
extern float vx ; // 90 phase invers of acceleration . 
extern float vy ; 
extern float px ;
extern float py ; 
extern float dA ;

extern uint32_t test_var;
extern String LAST_COMMAND;
// ---------- Serial communication ------------
extern HardwareSerial ST_SERIAL; // (PRINT)Serial communication via ST-Link (debug
extern HardwareSerial PI_SERIAL; // command line from pi 
extern HardwareSerial LORA_SERIAL; // command line from pi 
void setup_serials();

// sys stuf 
extern int LOCKOUT;
extern int INDEX ;
extern int INDEX_CAMS ;

extern int BASE_ID ;
extern int ACTIVE_CAM_ID ;
extern int COMMAND_ID ; 

extern bool TAKE_PICTURE_MODE;
extern int BREAKFLIPPER;

// LAST REPORT VAR 
extern int LAST_R_CAM_ID;
extern int LAST_R_CAM_STATUS;
extern int LAST_R_CAM_VOLTAGE_P;
extern int LAST_R_CAM_TP;
// gps and time 
extern int b_year;
extern int b_mon ;
extern int b_day;
extern int b_hr ;
extern int b_min ; 
extern bool gps_valid;
extern float b_long ;
extern float b_lad ;


extern bool GOTAREPORT;
