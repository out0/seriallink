#include <Arduino.h>
#include "usblink.h"

#define SERIAL_RCV_WAIT_DELAY_ms 2

#define MSG_START 0x10
#define HEAD_COUNT 2

typedef union
{
    float fval;
    uint8_t bval[sizeof(float)];
} floatp;

typedef union
{
    double fval;
    uint8_t bval[sizeof(double)];
} doublep;

typedef union
{
    long val;
    uint8_t bval[sizeof(long)];
} longp;

typedef union
{
    int val;
    uint8_t bval[sizeof(int)];
} intp;

void USBLink::wait_bus()
{
    delay(SERIAL_RCV_WAIT_DELAY_ms);
}

bool USBLink::read_bus(uint8_t &val)
{
    if (!bus_ready())
        return false;
    wait_bus();
    val = Serial.read();
    return true;
}

int USBLink::read_bus_header()
{
    
    uint8_t ch = MSG_START;
    int i = -1;


    while (i < HEAD_COUNT && ch == MSG_START) {
        ch = 0;
        if (!read_bus(ch)) {
            return -1;
        }
        i++;
    }

    if (i < HEAD_COUNT)
        return -1;

    read_bus(ch);
    return ch;
}

void USBLink::receive_loop()
{
    if (_rcv_size > 0)
        return;

    if (Serial.available() == 0)
        return;

    int msg_size = read_bus_header();


    if (msg_size <= 0 || msg_size > BUFFER_SIZE)
        return;

    uint8_t ch;
    for (int i = 0; i < msg_size; i++)
    {
        if (!read_bus(ch))
        {
            _rcv_size = 0;
            return;
        }
        rcv_buffer[_rcv_size++] = ch;
    }
}

void USBLink::send_loop()
{
    if (_snd_size <= 0)
        return;

    Serial.write((uint8_t)MSG_START);
    Serial.write((uint8_t)MSG_START);
    Serial.write(_snd_size);

    for (uint8_t i = 0; i < _snd_size; i++)
        Serial.write(snd_buffer[i]);

    Serial.flush();
    _snd_size = 0;
}

void USBLink::initialize(int bound_rate)
{
    Serial.begin(bound_rate);
}

uint8_t USBLink::read(int pos)
{
    if (pos < 0 || pos >= BUFFER_SIZE)
        return 0;
    return rcv_buffer[pos];
}

bool USBLink::read(int pos, uint8_t &val)
{
    if (pos < 0 || pos >= BUFFER_SIZE)
        return false;
    val = rcv_buffer[pos];
    return true;
}
bool USBLink::read(int pos, int &val)
{
    if (pos < 0 || pos + sizeof(int) > BUFFER_SIZE)
        return false;
    intp p;
    for (uint8_t i = 0; i < sizeof(int); i++)
        p.bval[i] = rcv_buffer[pos + i];
    val = p.val;
    return true;
}
bool USBLink::read(int pos, long &val)
{
    if (pos < 0 || pos + sizeof(long) > BUFFER_SIZE)
        return false;
    longp p;
    for (uint8_t i = 0; i < sizeof(long); i++)
        p.bval[i] = rcv_buffer[pos + i];
    val = p.val;
    return true;
}
bool USBLink::read(int pos, float &val)
{
    if (pos < 0 || pos + sizeof(float) > BUFFER_SIZE)
        return false;
    floatp p;
    for (uint8_t i = 0; i < sizeof(float); i++)
        p.bval[i] = rcv_buffer[pos + i];
    val = p.fval;
    return true;
}
bool USBLink::read(int pos, double &val)
{
    if (pos < 0 || pos + sizeof(double) > BUFFER_SIZE)
        return false;
    doublep p;
    for (uint8_t i = 0; i < sizeof(double); i++)
        p.bval[i] = rcv_buffer[pos + i];
    val = p.fval;
    return true;
}

bool USBLink::write(uint8_t val)
{
    if (_snd_size >= BUFFER_SIZE)
        return false;
    snd_buffer[_snd_size++] = val;
}
bool USBLink::write(int val)
{
    // if (_snd_size - BUFFER_SIZE > sizeof(int32_t))
    //     return false;
    intp p;
    p.val = val;
    for (uint8_t i = 0; i < sizeof(int32_t); i++)
        snd_buffer[_snd_size++] = p.bval[i];
    return true;
}
bool USBLink::write(long val)
{
    if (_snd_size - BUFFER_SIZE > sizeof(long))
        return false;
    longp p;
    p.val = val;
    for (uint8_t i = 0; i < sizeof(long); i++)
        snd_buffer[_snd_size++] = p.bval[i];
    return true;
}
bool USBLink::write(float val)
{
    if (_snd_size - BUFFER_SIZE > sizeof(float))
        return false;
    floatp p;
    p.fval = val;
    for (uint8_t i = 0; i < sizeof(float); i++)
        snd_buffer[_snd_size++] = p.bval[i];
    return true;
}
bool USBLink::write(double val)
{
    if (_snd_size - BUFFER_SIZE > sizeof(double))
        return false;
    doublep p;
    p.fval = val;
    for (uint8_t i = 0; i < sizeof(double); i++)
        snd_buffer[_snd_size++] = p.bval[i];
    return true;
}

void USBLink::rcv_data_finish_read()
{
    _rcv_size = 0;
}

uint8_t USBLink::rcv_size()
{
    return _rcv_size;
}

bool USBLink::bus_ready()
{
    return (Serial);
}

void USBLink::loop()
{
    send_loop();
    receive_loop();
}