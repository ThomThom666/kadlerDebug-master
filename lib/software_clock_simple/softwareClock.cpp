#include "softwareClock.h"


softwareClock::softwareClock()
{
  
}

void softwareClock::begin(float hz)
{
  // Works for float or int-like values safely
  _period_us = (uint32_t)lroundf(1000000.0f / hz);

  uint32_t now = micros();
  _prev_tick = now;
  _next_tick = now + _period_us;
}

bool softwareClock::waitNext()
{
  // Wrap-safe timing: use signed subtraction on uint32_t timestamps
  while ((int32_t)(_next_tick - micros()) > 0) {
    int32_t remaining = (int32_t)(_next_tick - micros());

    // Coarse sleep to save CPU, then fine wait
    if (remaining > 2000) {
      delay((uint32_t)(remaining / 1000));
    } else if (remaining > 0) {
      delayMicroseconds((uint32_t)remaining);
    }
  }

  uint32_t now = micros();
  _last_period_us = now - _prev_tick;
  _prev_tick = now;

  // Advance by exactly one period -> no drift
  _next_tick += _period_us;

  // If we are already behind the *new* deadline, resync and report overrun
  if ((int32_t)(micros() - _next_tick) > 0) {
    _next_tick = micros() + _period_us;
    return false;
  }
  return true;
}

void softwareClock :: setupSoftwareClock()
{
    ST_SERIAL.println("settingupclock");
    sample_periode = (uint32_t)((1/SAMPLERATE)*1000*1000); // micros
    ST_SERIAL.println(String(sample_periode)+"  :: sp");
    last_time = micros();
    now_time = micros();
}


void softwareClock :: clock_gate()
{   
    uint32_t now_time = micros();
    last_clock_delta = micros()-last_time;
    while ((now_time-last_time)<=sample_periode)
    {
        now_time = micros();
        delayMicroseconds(1);
    }
    ST_SERIAL.println("opppp : " +String(now_time-last_time));
    last_time = micros();

    
}


String softwareClock :: index_to(int ito){

    if(ito == 1 || ito == 83 || ito == 165 || ito == 247 || ito == 329 ){
        return "BEACON";
    }else{
        if(ito%2){
        
        return "CAM"+String(INDEX_CAMS);
        }else{
        return "BREAK";
        }
    }


}



