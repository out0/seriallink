#include <HardwareSerial.h>

#define BUFFER_SIZE 64

class USBLink
{
    uint8_t rcv_buffer[BUFFER_SIZE];
    uint8_t snd_buffer[BUFFER_SIZE];
    uint8_t _rcv_size;
    uint8_t _snd_size;

    void wait_bus();

    bool read_bus(uint8_t &val);

    int read_bus_header();

    void receive_loop();

    void send_loop();

public:
    USBLink()
    {
        _rcv_size = 0;
        _snd_size = 0;
    }

    void initialize();
    uint8_t read(int pos);

    bool read(int pos, uint8_t &val);
    bool read(int pos, int &val);
    bool read(int pos, long &val);
    bool read(int pos, float &val);
    bool read(int pos, double &val);

    bool write(uint8_t val);
    bool write(int val);
    bool write(long val);
    bool write(float val);
    bool write(double val);

    void rcv_data_finish_read();

    uint8_t rcv_size();

    bool bus_ready();

    void loop();
};