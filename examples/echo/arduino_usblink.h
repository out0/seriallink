#pragma once
#include <Arduino.h>

// ESP32: USB CDC serial is available via USB or UART0.
// Pass the desired HardwareSerial instance to initialize() if you want a
// different UART (e.g. Serial1 / Serial2).  Defaults to Serial (UART0/USB-CDC).

#define BUFFER_SIZE 64

class USBLink
{
    uint8_t  rcv_buffer[BUFFER_SIZE];
    uint8_t  snd_buffer[BUFFER_SIZE];
    uint8_t  _rcv_size;
    uint8_t  _snd_size;
    HardwareSerial* _serial;   // ← injectable serial port

    void wait_bus();
    bool read_bus(uint8_t &val);
    int  read_bus_header();
    void receive_loop();
    void send_loop();

public:
    USBLink() : _rcv_size(0), _snd_size(0), _serial(&Serial) {}

    // Optionally pass Serial1 / Serial2 for UART-based connections.
    void initialize(HardwareSerial* port = &Serial, uint32_t baud = 115200);

    uint8_t read(int pos);
    bool    read(int pos, uint8_t  &val);
    bool    read(int pos, int      &val);
    bool    read(int pos, long     &val);
    bool    read(int pos, float    &val);
    bool    read(int pos, double   &val);

    bool    write(uint8_t  val);
    bool    write(int      val);
    bool    write(long     val);
    bool    write(float    val);
    bool    write(double   val);

    void    rcv_data_finish_read();
    uint8_t rcv_size();
    bool    bus_ready();
    void    loop();
};
