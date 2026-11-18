#!/usr/bin/env python3
"""Show only the STM32 device-test readings on a terminal at 115200 baud."""
import glob
import os
import re
import select
import sys
import termios


def main():
    ports = glob.glob('/dev/serial/by-id/*STLink*')
    if len(ports) != 1:
        raise SystemExit('Connect one Nucleo through its ST-LINK USB connector.')
    try:
        fd = os.open(ports[0], os.O_RDWR | os.O_NOCTTY | os.O_NONBLOCK)
    except PermissionError:
        raise SystemExit('USB serial access denied. Check access to the connected Nucleo port.')
    try:
        settings = termios.tcgetattr(fd)
        settings[0] = settings[1] = settings[3] = 0
        settings[2] = termios.CS8 | termios.CREAD | termios.CLOCAL
        settings[4] = settings[5] = termios.B115200
        settings[6][termios.VMIN] = 0
        settings[6][termios.VTIME] = 1
        termios.tcsetattr(fd, termios.TCSANOW, settings)
        termios.tcflush(fd, termios.TCIFLUSH)
        print('STM32 sensor test — raw values, not degrees or lux. Ctrl+C exits.', flush=True)
        pending = b''
        while True:
            if not select.select([fd], [], [], 1)[0]:
                continue
            chunk = os.read(fd, 4096)
            if not chunk:
                raise SystemExit('Nucleo disconnected.')
            pending += chunk
            while b'\n' in pending:
                line, pending = pending.split(b'\n', 1)
                line = line.decode('ascii', errors='replace').strip()
                if re.fullmatch(r'LIGHT_RAW=\d+,TEMP_RAW=\d+,MS=\d+|SENSOR_ADC_ERROR', line):
                    print(line, flush=True)
            if len(pending) > 256:
                pending = b''
    except KeyboardInterrupt:
        pass
    finally:
        os.close(fd)


if __name__ == '__main__':
    try:
        main()
    except OSError as error:
        sys.exit('USB serial read failed: ' + str(error))
