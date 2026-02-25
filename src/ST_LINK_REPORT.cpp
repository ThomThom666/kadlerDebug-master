#include "ST_LINK_REPORT.h"
#include "globals.h"

void report() {
ST_SERIAL.print(ax_raw, 6);ST_SERIAL.print(",");
ST_SERIAL.print(ay_raw, 6);ST_SERIAL.print(",");
ST_SERIAL.print(ax, 6);    ST_SERIAL.print(",");
ST_SERIAL.print(ay, 6);    ST_SERIAL.print(",");
ST_SERIAL.print(vx, 6);    ST_SERIAL.print(",");
ST_SERIAL.print(vy, 6);    ST_SERIAL.print(",");
ST_SERIAL.print(px, 6);    ST_SERIAL.print(",");
ST_SERIAL.print(py, 6);    ST_SERIAL.print(",");
ST_SERIAL.print(dA, 6);    ST_SERIAL.print(",");
ST_SERIAL.print(last_clock_delta, 6);    ST_SERIAL.print(",");
ST_SERIAL.println();
}