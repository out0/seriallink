import sys
import time
from pyusblink import USBlink


def main():
    if len(sys.argv) < 2:
        print(f"Usage: {sys.argv[0]} <device>", file=sys.stderr)
        return 1

    device = sys.argv[1]

    with USBlink(device) as link:
        while True:
            if not link.bus_ready():
                print(f"opening connection to {device}")
                if link.connect():
                    print("connected")
                time.sleep(0.5)
                continue

            print("sending..")
            link.writeb_u8(22)
            link.loop()

            size = link.rcv_size()
            if size > 0:
                values = []
                for i in range(size):
                    ok, val = link.readb_u8(i)
                    values.append(val)

                print(f"received {size} bytes: [{' '.join(str(v) for v in values)}]")

                link.rcv_data_finish_read()

            time.sleep(0.5)
            link.loop()

    return 0


if __name__ == "__main__":
    sys.exit(main())