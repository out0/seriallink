
#include <stdio.h>
#include <chrono>
#include <thread>
#include "../../include/linux_usblink.h"

int main(int argc, char **argv)
{
    if (argc < 2)
    {
        fprintf(stderr, "Usage: %s <device>\n", argv[0]);
        return 1;
    }

    const char *device = argv[1];

    LinuxUSBLink link(device);

    while (true)
    {

        if (!link.bus_ready())
        {
            printf("opening connection to %s\n", device);
            if (link.connect()) {
                printf("connected\n");
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(500));
            continue;
        }

        printf("sending..\n");
        link.writeb(22);
        link.loop();

        uint8_t size = link.rcv_size();
        if (size > 0)
        {
            printf("received %d bytes: [", size);

            for (uint8_t i = 0; i < size; i++)
            {
                uint8_t val = link.readb(i);
                printf(" %d", val);
            }

            printf("]\n");

            link.rcv_data_finish_read();
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(500));
        link.loop();
    }
}