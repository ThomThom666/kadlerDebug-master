// fundamentals
#include <Arduino.h>
#include <math.h>
// src and include
#include "globals.h"
#include "ST_LINK_REPORT.h"
//libs
#include "softwareClock.h"
#include "COMMAND_MOD.h"
#include "loraE32.h"


#include "stm32f4xx_hal.h"
#include "HARDWARECLOCK.h"


#include <IWatchdog.h>
void printResetCause() {
  uint32_t csr = RCC->CSR;
  // IWDGRSTF bit means watchdog reset occurred
  bool wd = csr & RCC_CSR_IWDGRSTF;
  // clear flags
  RCC->CSR |= RCC_CSR_RMVF;
  if (wd) ST_SERIAL.println("Last reset: watchdog");
}
static void print_clock_info()
{
  SystemCoreClockUpdate();

  ST_SERIAL.println("---- CLOCK INFO ----");
  ST_SERIAL.print("SystemCoreClock: "); ST_SERIAL.println(SystemCoreClock);

  ST_SERIAL.print("SYSCLK: "); ST_SERIAL.println(HAL_RCC_GetSysClockFreq());
  ST_SERIAL.print("HCLK  : "); ST_SERIAL.println(HAL_RCC_GetHCLKFreq());
  ST_SERIAL.print("PCLK1 : "); ST_SERIAL.println(HAL_RCC_GetPCLK1Freq());
  ST_SERIAL.print("PCLK2 : "); ST_SERIAL.println(HAL_RCC_GetPCLK2Freq());

  uint32_t src = __HAL_RCC_GET_SYSCLK_SOURCE();
  if (src == RCC_SYSCLKSOURCE_STATUS_HSI) ST_SERIAL.println("SYSCLK source: HSI");
  else if (src == RCC_SYSCLKSOURCE_STATUS_HSE) ST_SERIAL.println("SYSCLK source: HSE");
  else if (src == RCC_SYSCLKSOURCE_STATUS_PLLCLK) ST_SERIAL.println("SYSCLK source: PLL");
  else ST_SERIAL.println("SYSCLK source: UNKNOWN");

  RCC_OscInitTypeDef osc{};
  // Some cores declare this as void, so don't compare return value.
  HAL_RCC_GetOscConfig(&osc);

  if (osc.PLL.PLLState == RCC_PLL_ON) {
    ST_SERIAL.print("PLL source: ");
    ST_SERIAL.println((osc.PLL.PLLSource == RCC_PLLSOURCE_HSE) ? "HSE" : "HSI");
    ST_SERIAL.print("PLLM: "); ST_SERIAL.println(osc.PLL.PLLM);
    ST_SERIAL.print("PLLN: "); ST_SERIAL.println(osc.PLL.PLLN);
    ST_SERIAL.print("PLLP: "); ST_SERIAL.println(osc.PLL.PLLP);
    ST_SERIAL.print("PLLQ: "); ST_SERIAL.println(osc.PLL.PLLQ);
  } else {
    ST_SERIAL.println("PLL: OFF");
  }

  ST_SERIAL.println("--------------------");
}
// libs
softwareClock CLOCK;
COMMAND_MOD CMOD;
loraE32Class LORA_MOD;

void setup()
{
    setup_serials(); // comes from globals.h
   // CLOCK.setupSoftwareClock(); // software clock , is set to samplerate from globals.h
   CLOCK.begin(2.0f); 
   LORA_MOD.setup();
   // pinMode(PB10,OUTPUT);
   // digitalWrite(PB10,LOW);
    print_clock_info();
     


    // hardware pin out 
  // remove below from master final 
  pinMode(PC10, OUTPUT);
  pinMode(PC11, OUTPUT);
  pinMode(PC12, OUTPUT);

  pinMode(PC13, OUTPUT); // IRLed

  pinMode(PC9, OUTPUT); // CM_PoEn

  // One by one (active-low)
  digitalWrite(PC10, LOW); // ON
  delay(200);
  digitalWrite(PC10, HIGH); // OFF

  digitalWrite(PC11, LOW); // ON
  delay(200);
  digitalWrite(PC11, HIGH); // OFF

  digitalWrite(PC12, LOW); // ON
  delay(200);
  digitalWrite(PC12, HIGH); // OFF

  // All ON
  digitalWrite(PC10, LOW);
  digitalWrite(PC11, LOW);
  digitalWrite(PC12, LOW);
  delay(500);

  // All OFF
  digitalWrite(PC10, HIGH);
  digitalWrite(PC11, HIGH);
  digitalWrite(PC12, HIGH);
  delay(500);



  digitalWrite(PC13, HIGH); // IR on
  delay(200);
  digitalWrite(PC13, LOW); // IR off
  delay(200);

  digitalWrite(PC9, LOW); // CM off
  delay(100);


  // do lock out routine 
  // first we wake up the lora and listen for cameras and other beacons
  // den lytteer altid ingen grund til at vække den
    const uint32_t start = millis();
    LOCKOUT = false;

    // Optional: clear stale bytes before listening
    while (LORA_SERIAL.available()) (void)LORA_SERIAL.read();

    while (!LOCKOUT && (uint32_t)(millis() - start) < 200000UL) {
      // Short window so you stay responsive and don’t block too long
      LORA_MOD.sniffAnyCamOrBeacon_v2(50);
    }

    if (LOCKOUT) {
      ST_SERIAL.println("LOCKOUT: heard LoRa traffic");
    } else {
      ST_SERIAL.println("No traffic heard in lockout window");
    }



  ST_SERIAL.println("---- WATCHGOG ---- ");
  IWatchdog.begin(10000000);
  printResetCause();
  ST_SERIAL.println("---- WATCHGOG ---- ");
  // remove the above from master in end 
  
  rtc_lse_2hz_init(); // so if lock out gets put to true at some point 
  

}
uint32_t debug_time_1 =0;
uint32_t debug_time_2 = 0;
void loop()
{
  if (!tick2Hz) return;
  tick2Hz = false;

  
  if(LOCKOUT == true){
    
    /*
    if (!tick2Hz) return;
    tick2Hz = false;
    */
    IWatchdog.reload();
    // listen for cameras 
    // we want a comand that listen for lock out 
      CMOD.read_command(); // reading if lock out should end
      bool ok =LORA_MOD.receivePacket8StartFEFE_old(475);
      ST_SERIAL.print("msg recived ok: ");
      ST_SERIAL.println(ok);
      if(ok==true){
      CMOD.report_to_pi(LAST_R_CAM_ID,LAST_R_CAM_STATUS,LAST_R_CAM_VOLTAGE_P,LOCKOUT);
      }
          /*
          if( LOCKOUT == false){
          rtc_lse_2hz_init(); // so if lock out gets put to true at some point 
          }
          */

  }else{
  // bool ontime = CLOCK.waitNext();   // tick at 2 Hz
  /*
  if (!tick2Hz) return;
  tick2Hz = false;
  */
  debug_time_1 = millis();
  
  IWatchdog.reload();

  CMOD.read_command();
  
 
  String to_string = CLOCK.index_to(INDEX);

  if(to_string=="BEACON"){
    ST_SERIAL.print("INDEX : "+String(INDEX)+"  |  ito : "+to_string);
    bool ok = false;
    if(COMMAND_ID==2){
      ok = LORA_MOD.transmit_signal_v3(BASE_ID,INDEX,0,0);
    }else{
      ok = LORA_MOD.transmit_signal_v3(BASE_ID,INDEX,ACTIVE_CAM_ID,COMMAND_ID);
    }
    //bool ok = LORA_MOD.transmit_signal_v3(BASE_ID,INDEX,ACTIVE_CAM_ID,COMMAND_ID);
    ST_SERIAL.print("msg send ok: ");
    ST_SERIAL.println(ok);
    // null command 
    if(COMMAND_ID!=2){
    ACTIVE_CAM_ID = 0;
    COMMAND_ID = 0;
    }

  }


  if(to_string.substring(0,3)=="CAM"){
    // listen for package 
       ST_SERIAL.print("INDEX : "+String(INDEX)+"  |  ito : "+to_string);
      //bool ok =LORA_MOD.receivePacket8StartFEFE(475);
      bool ok = LORA_MOD.receivePacket8StartFEFE(475, INDEX_CAMS);
      /*
      if (ok && LAST_R_CAM_ID != INDEX_CAMS) {
          ST_SERIAL.println(" CRITICAL: cam_id mismatch despite validation!");
          ok = false;
      }
      */
      ST_SERIAL.print("msg recived ok: ");
      ST_SERIAL.println(ok);
      
      // if okay 
      if(ok==true){
      CMOD.report_to_pi(LAST_R_CAM_ID,LAST_R_CAM_STATUS,LAST_R_CAM_VOLTAGE_P,LOCKOUT);
      }
  }
  //breakme

    if(to_string=="BREAK"){
     ST_SERIAL.println("INDEX : "+String(INDEX)+"  |  ito : "+to_string);
    if(TAKE_PICTURE_MODE == true){
      ST_SERIAL.println("itp");
      if(BREAKFLIPPER == 0){
        ST_SERIAL.println("ttp 0 :: " +String(INDEX));
        // send
        // bool ok = LORA_MOD.transmit_signal_v3(BASE_ID,INDEX,ACTIVE_CAM_ID,COMMAND_ID);
        // we need transimit signal gps_add
         bool ok = LORA_MOD.transmit_signal_v4(BASE_ID,INDEX,ACTIVE_CAM_ID,COMMAND_ID,b_year,b_mon,b_day,b_hr,b_min,b_lad,b_long);
         ST_SERIAL.print("msg send tp ok: ");
         ST_SERIAL.println(ok);
      }else{
        ST_SERIAL.println("ttp 1 :: " +String(INDEX));
        // wait for handshake 
        // we need to implement a larger send / recive msg on handshake, since we need to acount for the gps .
        ST_SERIAL.print("looking for handshake");
              bool ok =LORA_MOD.receivePacket8StartFEFE(475,ACTIVE_CAM_ID);
              ST_SERIAL.print("msg recived ok ending hand shake : ");
              ST_SERIAL.println(ok);
              TAKE_PICTURE_MODE =false;
              BREAKFLIPPER=0;
              PI_SERIAL.println(String(LAST_R_CAM_ID)+","+String(LAST_R_CAM_TP));
      }
      
      
      BREAKFLIPPER +=1;
      if(BREAKFLIPPER==2){
        BREAKFLIPPER=0;
      }

    }

    }




    INDEX +=1;
    // have been modet 120
      if(INDEX==247){
    INDEX=1;
  }

  // null cam index 
  if(to_string.substring(0,3)=="CAM"){
    INDEX_CAMS+=1;
  }
  // have been modet 120
  if(INDEX_CAMS==121){
    INDEX_CAMS =1;
  }


          debug_time_2 = millis();
          ST_SERIAL.println("Base loop_time : " +String(debug_time_2-debug_time_1) );


  }




}


