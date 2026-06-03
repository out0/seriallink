#include <iostream>
#include <cstdint>
#include <cstring>

#include <fcntl.h>
#include <unistd.h>
#include <termios.h>

int main()
{
    const char* port = "/dev/ttyACM0";

    // Open serial port
    int fd = open(port, O_RDWR | O_NOCTTY | O_SYNC);
    if (fd < 0) {
        std::cerr << "Failed to open " << port
                  << ": " << strerror(errno) << std::endl;
        return 1;
    }

    // Configure serial port
    struct termios tty{};
    if (tcgetattr(fd, &tty) != 0) {
        std::cerr << "tcgetattr failed: "
                  << strerror(errno) << std::endl;
        close(fd);
        return 1;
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

    tty.c_cc[VMIN]  = 1;
    tty.c_cc[VTIME] = 1;

    if (tcsetattr(fd, TCSANOW, &tty) != 0) {
        std::cerr << "tcsetattr failed: "
                  << strerror(errno) << std::endl;
        close(fd);
        return 1;
    }

    // Give Arduino time after auto-reset (optional)
    sleep(2);

    uint8_t value = 42;

    ssize_t written = write(fd, &value, sizeof(value));
    if (written != sizeof(value)) {
        std::cerr << "Failed to write byte" << std::endl;
    } else {
        std::cout << "Sent: " << static_cast<int>(value) << std::endl;
    }

    tcdrain(fd); // Wait until transmission completes
    close(fd);

    return 0;
}