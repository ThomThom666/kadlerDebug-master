#ifndef SOFTWARECLOCK_H
#define SOFTWARECLOCK_H

#include <Arduino.h>
#include "globals.h"

class softwareClock
{
public:
    // clase instantiater call 
    softwareClock();
    // setupfunction
    void setupSoftwareClock();
    // function stack
    void clock_gate();
    String index_to(int n_index);


      void begin(float hz);
        // Blocks until the next tick. Returns false if you missed the deadline (overrun).
        bool waitNext();

        uint32_t lastPeriodUs() const { return _last_period_us; }
private:

    uint32_t last_time =0;
    uint32_t now_time = 0;
    uint32_t sample_periode = 0;


      uint32_t _period_us = 0;
        uint32_t _next_tick = 0;
        uint32_t _prev_tick = 0;
            uint32_t _last_period_us = 0;


};

#endif 
