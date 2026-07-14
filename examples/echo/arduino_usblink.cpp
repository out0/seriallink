#include <Arduino.h>
#include "arduino_usblink.h"

#define SERIAL_RCV_WAIT_DELAY_ms 2

#define MSG_START   0x10
#define HEAD_COUNT  2

// ---------------------------------------------------------------------------
// Type-punning unions
// On ESP32 (Xtensa / RISC-V) float=4 B, double=8 B, long=4 B, int=4 B.
// Using fixed-width sizes makes the protocol unambiguous across platforms.
// ---------------------------------------------------------------------------
typedef union { float    fval; uint8_t bval[4]; } floatp;
typedef union { double   fval; uint8_t bval[8]; } doublep;
typedef union { int32_t  val;  uint8_t bval[4]; } intp;
typedef union { int32_t  val;  uint8_t bval[4]; } longp;   // long==int32 on ESP32

// ---------------------------------------------------------------------------
// initialize
// ---------------------------------------------------------------------------
void USBLink::initialize(HardwareSerial* port, uint32_t baud)
{
    _serial = port;
    // ESP32 USB-CDC (Serial) needs begin() just like classic Arduino.
    // For Serial1/Serial2 the default pins are used; caller can remap pins
    // beforehand with Serial1.begin(baud, SERIAL_8N1, RX_PIN, TX_PIN).
    _serial->begin(baud);

    // Wait up to 2 s for the USB-CDC host connection (native USB boards).
    // On UART-only targets this resolves immediately.
    uint32_t t0 = millis();
    while (!(*_serial) && (millis() - t0 < 2000))
        delay(10);
}

// ---------------------------------------------------------------------------
// Internal bus helpers
// ---------------------------------------------------------------------------
void USBLink::wait_bus()
{
    delay(SERIAL_RCV_WAIT_DELAY_ms);
}

bool USBLink::read_bus(uint8_t &val)
{
    if (!bus_ready())
        return false;
    wait_bus();
    int b = _serial->read();
    if (b < 0)
        return false;
    val = (uint8_t)b;
    return true;
}

int USBLink::read_bus_header()
{
    uint8_t ch = 0;
    for (int i = 0; i < HEAD_COUNT; i++)
    {
        if (!read_bus(ch) || ch != MSG_START)
            return -1;
    }
    if (!read_bus(ch))
        return -1;
    return (int)ch;
}

// ---------------------------------------------------------------------------
// receive_loop / send_loop
// ---------------------------------------------------------------------------
void USBLink::receive_loop()
{
    if (_rcv_size > 0)
        return;
    if (_serial->available() == 0)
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

    _serial->write((uint8_t)MSG_START);
    _serial->write((uint8_t)MSG_START);
    _serial->write(_snd_size);

    for (uint8_t i = 0; i < _snd_size; i++)
        _serial->write(snd_buffer[i]);

    _serial->flush();
    _snd_size = 0;
}

// ---------------------------------------------------------------------------
// Public read overloads
// ---------------------------------------------------------------------------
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
    if (pos < 0 || pos + (int)sizeof(intp) > BUFFER_SIZE)
        return false;
    intp p;
    for (uint8_t i = 0; i < sizeof(intp); i++)
        p.bval[i] = rcv_buffer[pos + i];
    val = p.val;
    return true;
}

bool USBLink::read(int pos, long &val)
{
    // long is 32-bit on ESP32; wire format is 4 bytes (same as int).
    if (pos < 0 || pos + (int)sizeof(longp) > BUFFER_SIZE)
        return false;
    longp p;
    for (uint8_t i = 0; i < sizeof(longp); i++)
        p.bval[i] = rcv_buffer[pos + i];
    val = (long)p.val;
    return true;
}

bool USBLink::read(int pos, float &val)
{
    if (pos < 0 || pos + (int)sizeof(floatp) > BUFFER_SIZE)
        return false;
    floatp p;
    for (uint8_t i = 0; i < sizeof(floatp); i++)
        p.bval[i] = rcv_buffer[pos + i];
    val = p.fval;
    return true;
}

bool USBLink::read(int pos, double &val)
{
    // On ESP32 double is 8 bytes (true 64-bit), unlike AVR where it equals float.
    if (pos < 0 || pos + (int)sizeof(doublep) > BUFFER_SIZE)
        return false;
    doublep p;
    for (uint8_t i = 0; i < sizeof(doublep); i++)
        p.bval[i] = rcv_buffer[pos + i];
    val = p.fval;
    return true;
}

// ---------------------------------------------------------------------------
// Public write overloads
// ---------------------------------------------------------------------------
bool USBLink::write(uint8_t val)
{
    if (_snd_size >= BUFFER_SIZE)
        return false;
    snd_buffer[_snd_size++] = val;
    return true;
}

bool USBLink::write(int val)
{
    if (_snd_size + (int)sizeof(intp) > BUFFER_SIZE)   // ← fixed bounds check
        return false;
    intp p;
    p.val = val;
    for (uint8_t i = 0; i < sizeof(intp); i++)
        snd_buffer[_snd_size++] = p.bval[i];
    return true;
}

bool USBLink::write(long val)
{
    if (_snd_size + (int)sizeof(longp) > BUFFER_SIZE)
        return false;
    longp p;
    p.val = (int32_t)val;
    for (uint8_t i = 0; i < sizeof(longp); i++)
        snd_buffer[_snd_size++] = p.bval[i];
    return true;
}

bool USBLink::write(float val)
{
    if (_snd_size + (int)sizeof(floatp) > BUFFER_SIZE)
        return false;
    floatp p;
    p.fval = val;
    for (uint8_t i = 0; i < sizeof(floatp); i++)
        snd_buffer[_snd_size++] = p.bval[i];
    return true;
}

bool USBLink::write(double val)
{
    // double is 8 bytes on ESP32 — make sure there's room.
    if (_snd_size + (int)sizeof(doublep) > BUFFER_SIZE)
        return false;
    doublep p;
    p.fval = val;
    for (uint8_t i = 0; i < sizeof(doublep); i++)
        snd_buffer[_snd_size++] = p.bval[i];
    return true;
}

// ---------------------------------------------------------------------------
// Misc
// ---------------------------------------------------------------------------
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
    return (bool)(*_serial);
}

void USBLink::loop()
{
    send_loop();
    receive_loop();
}
