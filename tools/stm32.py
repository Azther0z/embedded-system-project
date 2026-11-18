#!/usr/bin/env python3
"""Build the existing CubeMX sources without starting CubeIDE."""
import pathlib
import subprocess
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
TOOLCHAIN = ROOT / '.tools/arm-gnu-toolchain-14.3.rel1-x86_64-arm-none-eabi/bin'
BUILD = ROOT / '.build/stm32'
PROJECT = ROOT / 'project'
ELF = BUILD / 'room-guard.elf'
OPENOCD = ROOT / '.tools/arduino/data/packages/esp32/tools/openocd-esp32/v0.12.0-esp32-20250707'


def run(args):
    subprocess.run([str(x) for x in args], cwd=ROOT, check=True)


def build():
    gcc = TOOLCHAIN / 'arm-none-eabi-gcc'
    if not gcc.is_file():
        raise SystemExit('Missing project-local Arm GNU Toolchain 14.3.rel1.')
    BUILD.mkdir(parents=True, exist_ok=True)
    flags = ['-mcpu=cortex-m4', '-mthumb', '-mfpu=fpv4-sp-d16', '-mfloat-abi=hard']
    startup = BUILD / 'startup.o'
    run([gcc, *flags, '-x', 'assembler-with-cpp', '-c',
         PROJECT / 'Core/Startup/startup_stm32f411retx.s', '-o', startup])
    includes = ['Core/Inc', 'Drivers/STM32F4xx_HAL_Driver/Inc',
                'Drivers/STM32F4xx_HAL_Driver/Inc/Legacy',
                'Drivers/CMSIS/Device/ST/STM32F4xx/Include', 'Drivers/CMSIS/Include']
    sources = sorted((PROJECT / 'Core/Src').glob('*.c'))
    sources += sorted((PROJECT / 'Drivers/STM32F4xx_HAL_Driver/Src').glob('*.c'))
    run([gcc, *flags, '-std=gnu11', '-Og', '-g3', '-Wall', '-Wextra',
         '-ffunction-sections', '-fdata-sections', '-DUSE_HAL_DRIVER', '-DSTM32F411xE',
         *['-I' + str(PROJECT / p) for p in includes], *sources, startup,
         '-T' + str(PROJECT / 'STM32F411RETX_FLASH.ld'),
         '--specs=nano.specs', '--specs=nosys.specs', '-Wl,--gc-sections',
         '-Wl,-Map=' + str(BUILD / 'room-guard.map'), '-o', ELF])
    run([TOOLCHAIN / 'arm-none-eabi-size', ELF])
    run([TOOLCHAIN / 'arm-none-eabi-objcopy', '-O', 'ihex', ELF, BUILD / 'room-guard.hex'])
    print('STM32 build passed:', ELF)


def flash():
    if not ELF.is_file():
        raise SystemExit('Build first: python3 tools/stm32.py build')
    # ELF path is generated here, not user-supplied OpenOCD command text.
    run([OPENOCD / 'bin/openocd', '-s', OPENOCD / 'share/openocd/scripts',
         '-f', 'interface/stlink.cfg', '-f', 'target/stm32f4x.cfg',
         '-c', 'gdb_port disabled; tcl_port disabled; telnet_port disabled',
         '-c', 'program {' + str(ELF) + '} verify reset exit'])


if __name__ == '__main__':
    if sys.argv[1:] == ['build']:
        build()
    elif sys.argv[1:] == ['flash']:
        flash()
    else:
        raise SystemExit('Usage: python3 tools/stm32.py {build|flash}')
