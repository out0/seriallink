
#include "arduino_usblink.h"

USBLink link;

void setup()
{
    pinMode(LED_BUILTIN, OUTPUT);
    link.initialize();
}

void loop()
{
    link.loop();
    if (link.bus_ready())
        digitalWrite(LED_BUILTIN, HIGH);
    else
    {
        digitalWrite(LED_BUILTIN, LOW);
        return;
    }

    uint8_t size = link.rcv_size();
    if (size == 0)
        return;

    for (uint8_t i = 0; i < size; i++)
    {
        uint8_t ch = link.read(i);
        if (ch < 0)
            break;
        link.write(ch);
    }

    link.rcv_data_finish_read();
}