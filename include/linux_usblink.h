#define BUFFER_SIZE 64
#include <stdint-gcc.h>

class LinuxUSBLink
{
    const char *_device;
    int _fd;
    bool _valid;
    uint8_t _rcv_buffer[BUFFER_SIZE];
    uint8_t _snd_buffer[BUFFER_SIZE+3];
    uint8_t _rcv_size;
    uint8_t _snd_size;    

    int _async_read(uint8_t *buffer, int max, int offset);
    void _loop_write();
    void _loop_read();
    int read_header();

public:
    LinuxUSBLink(const char *device) : _device(device), _rcv_size(0), _snd_size(3), _valid(false) {}


    bool connect();

    uint8_t readb(int pos);
    bool readb(int pos, uint8_t &val);
    bool readb(int pos, int &val);
    bool readb(int pos, long &val);
    bool readb(int pos, float &val);
    bool readb(int pos, double &val);
   
    bool writeb(uint8_t val);
    bool writeb(int val);
    bool writeb(long val);
    bool writeb(float val);
    bool writeb(double val);

    void rcv_data_finish_read();

    uint8_t rcv_size();

    bool bus_ready();

    void loop();
};