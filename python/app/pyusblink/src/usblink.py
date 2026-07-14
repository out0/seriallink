import ctypes
import os

class USBlink:
    ''' Creates a USB link between two endpoints
    '''
    link: ctypes.c_void_p
    _timeout: float

    def __init__(self, device: str):
        USBlink.setup_cpp_lib()
        self._handle = USBlink.lib.usblink_create(device.encode("utf-8"))

    def destroy(self):
        if self._handle:
            USBlink.lib.usblink_destroy(self._handle)
            self._handle = None

    def __del__(self):
        self.destroy()

    def __enter__(self):
        return self

    def __exit__(self, exc_type, exc_val, exc_tb):
        self.destroy()

    @classmethod
    def setup_cpp_lib(cls) -> None:
        if hasattr(USBlink, "lib"):
            return

        lib_path = os.path.join(os.path.dirname(
            __file__), "../cpp", "libusblink.so")

        USBlink.lib = ctypes.CDLL(lib_path)

        USBlink.lib.usblink_create.argtypes = [ctypes.c_char_p]
        USBlink.lib.usblink_create.restype = ctypes.c_void_p

        USBlink.lib.usblink_destroy.argtypes = [ctypes.c_void_p]
        USBlink.lib.usblink_destroy.restype = None


        USBlink.lib.usblink_connect.argtypes = [ctypes.c_void_p]
        USBlink.lib.usblink_connect.restype = ctypes.c_bool      

        USBlink.lib.usblink_readb_u8.argtypes = [ctypes.c_void_p, ctypes.c_int, ctypes.POINTER(ctypes.c_uint8)]
        USBlink.lib.usblink_readb_u8.restype = ctypes.c_bool

        USBlink.lib.usblink_readb_int.argtypes = [ctypes.c_void_p, ctypes.c_int, ctypes.POINTER(ctypes.c_int)]
        USBlink.lib.usblink_readb_int.restype = ctypes.c_bool

        USBlink.lib.usblink_readb_long.argtypes = [ctypes.c_void_p, ctypes.c_int, ctypes.POINTER(ctypes.c_long)]
        USBlink.lib.usblink_readb_long.restype = ctypes.c_bool

        USBlink.lib.usblink_readb_float.argtypes = [ctypes.c_void_p, ctypes.c_int, ctypes.POINTER(ctypes.c_float)]
        USBlink.lib.usblink_readb_float.restype = ctypes.c_bool

        USBlink.lib.usblink_readb_double.argtypes = [ctypes.c_void_p, ctypes.c_int, ctypes.POINTER(ctypes.c_double)]
        USBlink.lib.usblink_readb_double.restype = ctypes.c_bool

        USBlink.lib.usblink_writeb_u8.argtypes = [ctypes.c_void_p, ctypes.c_uint8]
        USBlink.lib.usblink_writeb_u8.restype = ctypes.c_bool

        USBlink.lib.usblink_writeb_int.argtypes = [ctypes.c_void_p, ctypes.c_int]
        USBlink.lib.usblink_writeb_int.restype = ctypes.c_bool

        USBlink.lib.usblink_writeb_long.argtypes = [ctypes.c_void_p, ctypes.c_long]
        USBlink.lib.usblink_writeb_long.restype = ctypes.c_bool

        USBlink.lib.usblink_writeb_float.argtypes = [ctypes.c_void_p, ctypes.c_float]
        USBlink.lib.usblink_writeb_float.restype = ctypes.c_bool

        USBlink.lib.usblink_writeb_double.argtypes = [ctypes.c_void_p, ctypes.c_double]
        USBlink.lib.usblink_writeb_double.restype = ctypes.c_bool

        USBlink.lib.usblink_rcv_data_finish_read.argtypes = [ctypes.c_void_p]
        USBlink.lib.usblink_rcv_data_finish_read.restype = None

        USBlink.lib.usblink_rcv_size.argtypes = [ctypes.c_void_p]
        USBlink.lib.usblink_rcv_size.restype = ctypes.c_uint8

        USBlink.lib.usblink_bus_ready.argtypes = [ctypes.c_void_p]
        USBlink.lib.usblink_bus_ready.restype = ctypes.c_bool

        USBlink.lib.usblink_loop.argtypes = [ctypes.c_void_p]
        USBlink.lib.usblink_loop.restype = None

    def connect(self) -> bool:
        return USBlink.lib.usblink_connect(self._handle)

    def _read(self, cfunc, ctype, pos):
        val = ctype()
        ok = cfunc(self._handle, pos, ctypes.byref(val))
        return (ok, val.value)  # plain Python int/float, no ctypes leak

    def readb_u8(self, pos):
        return self._read(USBlink.lib.usblink_readb_u8, ctypes.c_uint8, pos)

    def readb_int(self, pos):
        return self._read(USBlink.lib.usblink_readb_int, ctypes.c_int, pos)

    def readb_long(self, pos):
        return self._read(USBlink.lib.usblink_readb_long, ctypes.c_long, pos)

    def readb_float(self, pos):
        return self._read(USBlink.lib.usblink_readb_float, ctypes.c_float, pos)

    def readb_double(self, pos):
        return self._read(USBlink.lib.usblink_readb_double, ctypes.c_double, pos)

    def writeb_u8(self, val):
        return USBlink.lib.usblink_writeb_u8(self._handle, val)

    def writeb_int(self, val):
        return USBlink.lib.usblink_writeb_int(self._handle, val)

    def writeb_long(self, val):
        return USBlink.lib.usblink_writeb_long(self._handle, val)

    def writeb_float(self, val):
        return USBlink.lib.usblink_writeb_float(self._handle, val)

    def writeb_double(self, val):
        return USBlink.lib.usblink_writeb_double(self._handle, val)
    
    def rcv_data_finish_read(self):
        return USBlink.lib.usblink_rcv_data_finish_read(self._handle)

    def rcv_size(self) -> int:
        return USBlink.lib.usblink_rcv_size(self._handle)

    def bus_ready(self) -> bool:
        return USBlink.lib.usblink_bus_ready(self._handle)

    def loop(self):
        return USBlink.lib.usblink_loop(self._handle)
