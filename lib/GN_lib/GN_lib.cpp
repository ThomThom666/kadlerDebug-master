#include "GN_lib.h" 


GNLIB::GNLIB(float somVar)
{
    float x=somVar;

}

void GNLIB :: setupGNLIB()
{

}


void GNLIB :: aGNfunc(float XX)
{
    test_var = XX;
    ST_SERIAL.println("fromlib");
}




