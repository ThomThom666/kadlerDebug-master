#include "COMMAND_MOD.h" 
#include "globals.h"

COMMAND_MOD::COMMAND_MOD()
{


}

void COMMAND_MOD :: setupCOMMAND_MOD()
{

}
void COMMAND_MOD :: report_to_pi(int idCam, int unitStatus,int batProcent,int lockOUT)
{
    String msg_to_r = String(idCam)+","+String(unitStatus)+","+String(batProcent)+","+String(lockOUT);
    PI_SERIAL.println(msg_to_r);
}

void COMMAND_MOD::read_command()
{
    while (PI_SERIAL.available() > 0)
    {
        char ch = PI_SERIAL.read();

        if (ch == '\n' || ch == '\r')
        {
            receivedPiMessage.trim();
            if (receivedPiMessage.length() > 0)
            {
                ST_SERIAL.println(receivedPiMessage);

                if (!parse_dispatch(receivedPiMessage))
                    ST_SERIAL.println("Invalid/unknown command line");

                LAST_COMMAND = receivedPiMessage;
                receivedPiMessage = "";
            }
        }
        else
        {
            receivedPiMessage += ch;
        }
    }
}
/*
void COMMAND_MOD :: read_command()
{
    //ST_SERIAL.println("st-commandline");
    while (PI_SERIAL.available() > 0)
    {
        char receivedChar = PI_SERIAL.read();

        if (receivedChar == '\n' || receivedChar == '\r')
        {
            ST_SERIAL.println(receivedPiMessage);
            // do parsing and update globals 
            parsing_command_v2(receivedPiMessage);
            LAST_COMMAND = receivedPiMessage;
            if (receivedPiMessage.length() > 0)
            {
                receivedPiMessage="";
            }
           
        }
        else
        {
            receivedPiMessage += receivedChar;
        }
         
    }




    
}
    */

bool COMMAND_MOD::parsing_command_v2(String s)
{

  s.replace("\r", "");
  s.replace("\n", "");
  s.trim();

  int p1 = s.indexOf(',');
  if (p1 < 0) return false;

  int p2 = s.indexOf(',', p1 + 1);
  if (p2 < 0) return false;

  int p3 = s.indexOf(',', p2 + 1);
  if (p3 < 0) return false;

  int p4 = s.indexOf(',', p3 + 1);
  if (p4 < 0) return false;

  // Ensure there isn't a 6th field (optional but usually desired)
  if (s.indexOf(',', p4 + 1) >= 0) return false;

  String a = s.substring(0, p1);      a.trim();
  String b = s.substring(p1 + 1, p2); b.trim();
  String c = s.substring(p2 + 1, p3); c.trim();
  String d = s.substring(p3 + 1, p4); d.trim();
  String e = s.substring(p4 + 1);     e.trim();

  ACTIVE_CAM_ID = a.toInt();
  COMMAND_ID = b.toInt();
  
  // parse c 
  String d1 = c.substring(0, 2);
  String d2 = c.substring(2, 4);
  String d3 = c.substring(4, 6);
  String d4 = c.substring(6, 8);
  String d5 = c.substring(8, 10);

  b_year = d1.toInt();
  b_mon = d2.toInt();
  b_day = d3.toInt();
  b_hr = d4.toInt();
  b_min = d5.toInt();
  gps_valid = true;
  ST_SERIAL.println( " test "+String(d)+" :: "+String(e));
  if( d == "none" || e == "none")
  {
    gps_valid = false;
  }

  if(gps_valid){
  b_lad = d.toFloat();
  b_long = e.toFloat();
  }else{
  b_lad = -1;
  b_long = -1;
  }
  ST_SERIAL.println( " test e "+String(b_lad)+" :: "+String(b_long));
  ST_SERIAL.println("command recived huzaar   !! " + String(ACTIVE_CAM_ID)+" ci | "+String(COMMAND_ID)+" co"+"|"+String(INDEX));
    if(COMMAND_ID == 2){
        ST_SERIAL.println("tpc : cid "+ String(ACTIVE_CAM_ID));
        TAKE_PICTURE_MODE =true;
        BREAKFLIPPER =0;
        
    }

  return true;
}



bool COMMAND_MOD::parse_dispatch(String s)
{
    s.replace("\r", "");
    s.replace("\n", "");
    s.trim();
    if (s.length() == 0) return false;

    // Count commas
    int commaCount = 0;
    for (int i = 0; i < s.length(); i++)
        if (s[i] == ',') commaCount++;

    if (commaCount == 1)
    {
        // New format: <digit>,<command>
        return parse_special_command(s);
    }
    else if (commaCount == 4)
    {
        // Old format: 5 fields
        return parsing_command_v2(s);
    }

    return false; // neither format
}


void COMMAND_MOD::parsing_command(String command_string)
{
    // Expect exactly "DDD,C" (e.g. "126,3" or "002,5")
    
    if (command_string.length() != 5) {
        // handle error
        ST_SERIAL.println("command length wrong !! "+String(command_string.length()));
        return;
    }

    // Check format: digit digit digit comma digit
    if (!isDigit(command_string[0]) ||
        !isDigit(command_string[1]) ||
        !isDigit(command_string[2]) ||
        command_string[3] != ','   ||
        !isDigit(command_string[4])) {
        // handle error
        ST_SERIAL.println("command format wrong  !! ");
        return;
    }

    int cam_id_token  = command_string.substring(0, 3).toInt();  // "002" -> 2
    int command_token = command_string.substring(4, 5).toInt();  // "5"   -> 5
    ST_SERIAL.println("command recived huzaar   !! " + String(cam_id_token)+" ci | "+String(command_token)+" co");
    ACTIVE_CAM_ID = cam_id_token;
    COMMAND_ID = command_token;

    // now if my command is 2 aka take picture , we need to set command state
    if(command_token == 2){
        ST_SERIAL.println("tpc : cid "+ String(ACTIVE_CAM_ID));
        TAKE_PICTURE_MODE =true;
        BREAKFLIPPER =0;
        
    }
    // optional: extra range checks
    // if (cam_id < 1 || cam_id > 200) return;
    // if (command < 1 || command > 9) return;

    // use cam_id and command for further processing...
}

bool COMMAND_MOD::parse_special_command(String s)
{
    s.replace("\r", "");
    s.replace("\n", "");
    s.trim();

    // Must be: <digit>,<non-empty>
    if (s.length() < 3) return false;
    if (!isDigit(s[0])) return false;
    if (s[1] != ',') return false;

    int id = s[0] - '0';
    String cmd = s.substring(2);
    cmd.trim();
    if (cmd.length() == 0) return false;

    ST_SERIAL.println("got valid lock out package");
    ST_SERIAL.print("id="); ST_SERIAL.println(id);
    ST_SERIAL.print("cmd="); ST_SERIAL.println(cmd);

    // If you ONLY want this to react to "take_controle", enforce it:
    if (cmd != "take_controle") return false;

    // Your previous logic:
    if (id == BASE_ID)
    {
        ST_SERIAL.println("iam taking control!");
        if (LOCKOUT == true) LOCKOUT = false;
    }
    else
    {
        ST_SERIAL.println("control is being handed over!");
        // whatever else you want here
        if (LOCKOUT == false) LOCKOUT = true;
    }

    return true;
}


void COMMAND_MOD::read_command_lo()
{
    while (PI_SERIAL.available() > 0)
    {
        char c = PI_SERIAL.read();

        if (c == '\n' || c == '\r')
        {
            receivedPiMessage.trim();                // remove spaces + CR/LF leftovers

            if (receivedPiMessage.length() > 0)
            {
                // Validate: digit, comma, non-empty command
                bool ok = (receivedPiMessage.length() >= 3) &&
                          isDigit(receivedPiMessage[0]) &&
                          (receivedPiMessage[1] == ',');

                if (ok)
                {
                    int id = receivedPiMessage[0] - '0';          // 0..9
                    String cmd = receivedPiMessage.substring(2);  // rest after "d,"
                    cmd.trim();

                    if (cmd.length() == 0) ok = false;

                    if (ok)
                    {
                        // Example use:
                        // id == 3, cmd == "take_controle"
                        ST_SERIAL.println("got valid lock out package");
                        ST_SERIAL.println("id="); ST_SERIAL.print(id);
                        ST_SERIAL.println(" cmd="); ST_SERIAL.println(cmd);

                        // TODO: parse cmd and update globals
                        if(id == BASE_ID){
                            ST_SERIAL.println(" iam taking control ! ");
                            if(LOCKOUT == true){
                                LOCKOUT =false;
                            }
                        }else{
                            ST_SERIAL.println(" control is being handet over ! ");
                            if(LOCKOUT == false){
                                LOCKOUT = true;
                            }
                        }
                        // parse and change state
                    }
                }

                if (!ok)
                {
                    ST_SERIAL.print("Invalid message: ");
                    ST_SERIAL.println(receivedPiMessage);
                }
            }

            receivedPiMessage = "";  // always clear after line end
        }
        else
        {
            receivedPiMessage += c;
        }
    }
}

/*

void COMMAND_MOD :: read_command_lo()
{
    //ST_SERIAL.println("st-commandline");
    while (PI_SERIAL.available() > 0)
    {
        char receivedChar = PI_SERIAL.read();

        if (receivedChar == '\n' || receivedChar == '\r')
        {
            ST_SERIAL.println("recived under lockout ");
            ST_SERIAL.println(receivedPiMessage);
            // do parsing and update globals 
        
            if (receivedPiMessage.length() > 0)
            {
                receivedPiMessage="";
            }
           
        }
        else
        {
            receivedPiMessage += receivedChar;
        }
         
    }




    
}

*/


