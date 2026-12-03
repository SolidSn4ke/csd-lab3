#!/usr/bin/env python3
"""Exercise production application/driver code with deterministic HAL/RTOS doubles.

This does not emulate the Cortex-M port or measure physical display throughput.
"""
import os
from pathlib import Path
import subprocess
import tempfile

root = Path(__file__).resolve().parents[1]
sources = ["app_rtos", "clock_app", "font", "i2c_bus", "mcp79411",
           "pca9538", "protocol", "rtc_datetime", "ssd1306", "uart_link"]
with tempfile.TemporaryDirectory(prefix="csd-lab4-tests-") as temp:
    binary = str(Path(temp) / "test_firmware")
    subprocess.run([
        os.environ.get("HOST_CC", "gcc"), "-std=c11", "-g", "-O1",
        "-Wall", "-Wextra", "-Werror", "-Wno-unused-parameter",
        "-fsanitize=address,undefined", "-fno-omit-frame-pointer",
        "-Itests/include", "-ICore/Inc", "tests/test_firmware.c",
        *[f"Core/Src/{name}.c" for name in sources], "-o", binary,
    ], cwd=root, check=True)
    subprocess.run([binary], cwd=root, check=True, timeout=15)
