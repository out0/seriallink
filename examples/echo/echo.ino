
#include "arduino_usblink.h"

USBLink ulink;


void setup()
{
    //pinMode(LED_BUILTIN, OUTPUT);
    ulink.initialize();
}

void loop()
{
    ulink.loop();
    // if (ulink.bus_ready())
    //     digitalWrite(LED_BUILTIN, HIGH);
    // else
    // {
    //     digitalWrite(LED_BUILTIN, LOW);
    //     return;
    // }

    uint8_t size = ulink.rcv_size();
    if (size == 0)
        return;

    for (uint8_t i = 0; i < size; i++)
    {
        uint8_t ch = ulink.read(i);
        if (ch < 0)
            break;
        ulink.write(ch);
    }

    ulink.rcv_data_finish_read();
}