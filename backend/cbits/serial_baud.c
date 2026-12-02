#include <termios.h>

int backend_serial_set_baud_115200(int fd)
{
    struct termios settings;
    if (tcgetattr(fd, &settings) == -1)
        return -1;
    if (cfsetispeed(&settings, B115200) == -1 ||
        cfsetospeed(&settings, B115200) == -1)
        return -1;
#ifdef CRTSCTS
    settings.c_cflag &= ~CRTSCTS;
#endif
    return tcsetattr(fd, TCSANOW, &settings);
}
