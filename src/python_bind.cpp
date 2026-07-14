#include "../include/linux_usblink.h"

extern "C"
{

  void *usblink_create(const char *device)
  {
    return static_cast<void *>(new LinuxUSBLink(device));
  }

  void usblink_destroy(void *handle)
  {
    delete static_cast<LinuxUSBLink *>(handle);
  }

  bool usblink_connect(void *handle)
  {
    return static_cast<LinuxUSBLink *>(handle)->connect();
  }

  bool usblink_readb_u8(void *handle, int pos, uint8_t *val)
  {
    return static_cast<LinuxUSBLink *>(handle)->readb(pos, *val);
  }

  bool usblink_readb_int(void *handle, int pos, int *val)
  {
    return static_cast<LinuxUSBLink *>(handle)->readb(pos, *val);
  }

  bool usblink_readb_long(void *handle, int pos, long *val)
  {
    return static_cast<LinuxUSBLink *>(handle)->readb(pos, *val);
  }

  bool usblink_readb_float(void *handle, int pos, float *val)
  {
    return static_cast<LinuxUSBLink *>(handle)->readb(pos, *val);
  }

  bool usblink_readb_double(void *handle, int pos, double *val)
  {
    return static_cast<LinuxUSBLink *>(handle)->readb(pos, *val);
  }

  bool usblink_writeb_u8(void *handle, uint8_t val)
  {
    return static_cast<LinuxUSBLink *>(handle)->writeb(val);
  }

  bool usblink_writeb_int(void *handle, int val)
  {
    return static_cast<LinuxUSBLink *>(handle)->writeb(val);
  }

  bool usblink_writeb_long(void *handle, long val)
  {
    return static_cast<LinuxUSBLink *>(handle)->writeb(val);
  }

  bool usblink_writeb_float(void *handle, float val)
  {
    return static_cast<LinuxUSBLink *>(handle)->writeb(val);
  }

  bool usblink_writeb_double(void *handle, double val)
  {
    return static_cast<LinuxUSBLink *>(handle)->writeb(val);
  }

  void usblink_rcv_data_finish_read(void *handle)
  {
    static_cast<LinuxUSBLink *>(handle)->rcv_data_finish_read();
  }

  uint8_t usblink_rcv_size(void *handle)
  {
    return static_cast<LinuxUSBLink *>(handle)->rcv_size();
  }

  bool usblink_bus_ready(void *handle)
  {
    return static_cast<LinuxUSBLink *>(handle)->bus_ready();
  }

  void usblink_loop(void *handle)
  {
    static_cast<LinuxUSBLink *>(handle)->loop();
  }
}