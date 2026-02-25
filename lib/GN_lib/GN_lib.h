#ifndef GNLIB_H
#define GNLIB_H

#include <Arduino.h>
#include <arm_math.h>
#include <arm_const_structs.h>
#include "globals.h"


#define SOMEVAR 254

// hard codet data , statick , and in flash , eks sim data
// is in the acompaning cpp. (maby look in to moving it to a seperate cpp)
extern const float32_t simsignal_data[SOMEVAR]; 


class GNLIB
{
public:
    // clase instantiater call 
    GNLIB(float somVar);
    // setupfunction
    void setupGNLIB();
    // function stack
    void aGNfunc(float XX);

private:
    // dynamic array , in ram
    float32_t aArray[SOMEVAR]={0}; 

};

#endif 
