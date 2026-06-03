#include <iostream>
#include <cstdint>
#include <cstring>

#include <fcntl.h>
#include <unistd.h>
#include <termios.h>
#include "../include/linux_usblink.h"

#define SERIAL_RCV_WAIT_DELAY_ms 2

#define MSG_START 0x10
#define HEAD_COUNT 2
#define BOUND_RATE B115200
#define SND_BUFFER_SIZE BUFFER_SIZE+3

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

bool LinuxUSBLink::connect()
{
    _fd = open(_device, O_RDWR | O_NOCTTY | O_SYNC | O_NONBLOCK);
    if (_fd < 0)
    {
        std::cerr << "Failed to open " << _device << ": " << strerror(errno) << std::endl;
        _valid = false;
        return false;
    }

    struct termios tty{};
    if (tcgetattr(_fd, &tty) != 0)
    {
        std::cerr << "tcgetattr failed: "
                  << strerror(errno) << std::endl;
        close(_fd);
        _valid = false;
        return false;
    }

    cfsetospeed(&tty, B115200);
    cfsetispeed(&tty, B115200);

    tty.c_cflag = (tty.c_cflag & ~CSIZE) | CS8; // 8-bit chars
    tty.c_cflag |= CLOCAL | CREAD;              // Enable receiver
    tty.c_cflag &= ~(PARENB | PARODD);          // No parity
    tty.c_cflag &= ~CSTOPB;                     // 1 stop bit
    tty.c_cflag &= ~CRTSCTS;                    // No flow control

    tty.c_iflag = 0;
    tty.c_oflag = 0;
    tty.c_lflag = 0;

    tty.c_cc[VMIN] = 1;
    tty.c_cc[VTIME] = 1;

    if (tcsetattr(_fd, TCSANOW, &tty) != 0)
    {
        std::cerr << "tcsetattr failed: "
                  << strerror(errno) << std::endl;
        close(_fd);
        _valid = false;
        return false;
    }

    _valid = true;
    return true;
}

void LinuxUSBLink::_loop_write()
{
    if (!_valid)
        return;

    if (_snd_size <= 3)
        return;

    ssize_t i = _snd_size;
   
    _snd_buffer[0] = MSG_START;
    _snd_buffer[1] = MSG_START;
    _snd_buffer[2] = _snd_size - 3;
    
    while (i > 0)
    {
        ssize_t written = write(_fd, &_snd_buffer, i);
        if (written == 0)
            return;
        i -= written;
    }

    _snd_size = 3;
}

bool LinuxUSBLink::writeb(uint8_t val)
{
    if (_snd_size >= SND_BUFFER_SIZE)
        return false;
    _snd_buffer[_snd_size++] = val;
    return true;
}
bool LinuxUSBLink::writeb(int val)
{
    if (_snd_size + sizeof(int32_t) >= SND_BUFFER_SIZE)
        return false;
    intp p;
    p.val = val;
    for (uint8_t i = 0; i < sizeof(int32_t); i++)
        _snd_buffer[_snd_size++] = p.bval[i];
    return true;
}
bool LinuxUSBLink::writeb(long val)
{
    if (_snd_size + sizeof(long) >= SND_BUFFER_SIZE)
        return false;
    longp p;
    p.val = val;
    for (uint8_t i = 0; i < sizeof(long); i++)
        _snd_buffer[_snd_size++] = p.bval[i];
    return true;
}
bool LinuxUSBLink::writeb(float val)
{
    if (_snd_size + sizeof(float) >= SND_BUFFER_SIZE)
        return false;
    floatp p;
    p.fval = val;
    for (uint8_t i = 0; i < sizeof(float); i++)
        _snd_buffer[_snd_size++] = p.bval[i];
    return true;
}
bool LinuxUSBLink::writeb(double val)
{
    if (_snd_size + sizeof(double) >= SND_BUFFER_SIZE)
        return false;
    doublep p;
    p.fval = val;
    for (uint8_t i = 0; i < sizeof(double); i++)
        _snd_buffer[_snd_size++] = p.bval[i];
    return true;
}

uint8_t LinuxUSBLink::readb(int pos)
{
    if (pos < 0 || pos >= BUFFER_SIZE)
        return 0;
    return _rcv_buffer[pos];
}
bool LinuxUSBLink::readb(int pos, uint8_t &val)
{
    if (pos < 0 || pos >= BUFFER_SIZE)
        return false;
    val = _rcv_buffer[pos];
    return true;
}
bool LinuxUSBLink::readb(int pos, int &val)
{
    if (pos < 0 || pos + sizeof(int) > BUFFER_SIZE)
        return false;
    intp p;
    for (uint8_t i = 0; i < sizeof(int); i++)
        p.bval[i] = _rcv_buffer[pos + i];
    val = p.val;
    return true;
}
bool LinuxUSBLink::readb(int pos, long &val)
{
    if (pos < 0 || pos + sizeof(long) > BUFFER_SIZE)
        return false;
    longp p;
    for (uint8_t i = 0; i < sizeof(long); i++)
        p.bval[i] = _rcv_buffer[pos + i];
    val = p.val;
    return true;
}
bool LinuxUSBLink::readb(int pos, float &val)
{
    if (pos < 0 || pos + sizeof(float) > BUFFER_SIZE)
        return false;
    floatp p;
    for (uint8_t i = 0; i < sizeof(float); i++)
        p.bval[i] = _rcv_buffer[pos + i];
    val = p.fval;
    return true;
}
bool LinuxUSBLink::readb(int pos, double &val)
{
    if (pos < 0 || pos + sizeof(double) > BUFFER_SIZE)
        return false;
    doublep p;
    for (uint8_t i = 0; i < sizeof(double); i++)
        p.bval[i] = _rcv_buffer[pos + i];
    val = p.fval;
    return true;
}

int LinuxUSBLink::_async_read(uint8_t *buffer, int max, int offset)
{
    if (!_valid)
        return -1;

    ssize_t n = read(_fd, buffer, max);
    if (n <= 0)
        return -1;
    return n;
}

int LinuxUSBLink::read_header()
{

    uint8_t buff[HEAD_COUNT + 1];

    int n = _async_read(buff, 3, 0);

    if (n != 3)
        return -1;

    for (int i = 0; i < HEAD_COUNT; i++)
        if (buff[i] != MSG_START)
            return -1;

    return buff[HEAD_COUNT];
}

void LinuxUSBLink::_loop_read()
{
    if (_rcv_size > 0)
        return;

    int remaining = read_header();
    uint8_t offset = 0;

    while (remaining > 0)
    {
        int n = _async_read(_rcv_buffer, remaining, offset);

        if (n <= 0)
        {
            _rcv_size = 0;
            return;
        }

        offset += n;
        remaining -= n;
    }

    _rcv_size = offset;
}

void LinuxUSBLink::rcv_data_finish_read()
{
    _rcv_size = 0;
}

uint8_t LinuxUSBLink::rcv_size()
{
    return _rcv_size;
}

bool LinuxUSBLink::bus_ready()
{
    return _valid;
}

void LinuxUSBLink::loop()
{
    _loop_read();
    _loop_write();
} 