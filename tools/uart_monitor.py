#!/usr/bin/env python3
"""Show only the STM32 device-test readings on a terminal at 115200 baud."""
import glob
import os
import re
import select
import sys
import termios


def main():
    bridge = sys.argv[1:] == ['--bridge']
    if sys.argv[1:] and not bridge:
        raise SystemExit('Usage: uart_monitor.py [--bridge]')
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
        print('STM32 bridge frames: SIM=1 simulated; V=3 raw-only; V=4 includes threshold confirmation; V=5 adds buzzer test confirmation; V=6 splits the two limits. Ctrl+C exits.' if bridge else
              'STM32 live ADC at 10 Hz; EMA10 uses alpha=2/11; mV uses raw counts and assumes 3.3 V. Not degrees or lux. Ctrl+C exits.', flush=True)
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
                pattern = (r'V=[123456],SEQ=\d+,MS=\d+,TEMP_CENTI=-?\d+,LIGHT=\d+,ALARM=[01],SIM=[01](?:,FAULT=[0-3])?(?:,TEMP_RAW=\d+)?(?:(?:,THRESHOLD=\d+|,LIGHT_LIMIT=\d+,TEMP_LIMIT=\d+),CMD=\d+)?(?:,BUZZ=\d+,TEST=[01])?'
                           if bridge else r'LIGHT_RAW=\d+,TEMP_RAW=\d+(?:,LIGHT_EMA10=\d+,TEMP_EMA10=\d+)?(?:,LIGHT_MV_EST=\d+,TEMP_MV_EST=\d+)?(?:,VREF_RAW=\d+)?,MS=\d+|SENSOR_ADC_ERROR')
                if re.fullmatch(pattern, line):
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
