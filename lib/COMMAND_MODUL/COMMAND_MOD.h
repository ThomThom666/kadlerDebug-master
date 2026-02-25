#ifndef CMOD_H
#define CMOD_H

#include <Arduino.h>
#include <arm_math.h>
#include <arm_const_structs.h>
#include "globals.h"

class COMMAND_MOD
{
public:
    // clase instantiater call 
    COMMAND_MOD();
    // setupfunction
    void setupCOMMAND_MOD();
    // function stack
    void read_command();
    void read_command_lo();
    bool parse_special_command(String s);
    bool parse_dispatch(String s);
    void parsing_command(String command_string);
    bool parsing_command_v2(String command_string);
    void report_to_pi(int idCam, int unitStatus,int batProcent,int lockOUT);

private:
    String receivedPiMessage = ""; 

};

#endif 
