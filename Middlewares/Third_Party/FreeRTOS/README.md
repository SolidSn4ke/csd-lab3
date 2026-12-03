# FreeRTOS kernel subset

Version: **V10.3.1**, as distributed in **STM32Cube FW_F4 V1.27.0**.

Copied without modifications from the locally installed STM32Cube package:

- `Source/tasks.c`, `queue.c`, `list.c`;
- `Source/include/*.h`;
- `Source/portable/GCC/ARM_CM4F/port.c` and `portmacro.h`;
- `Source/LICENSE` and ST integration history `Source/st_readme.txt`.

Only static tasks, a static queue, task notifications and a static mutex are
used. No heap implementation or CMSIS-RTOS adapter is linked. Application
configuration lives in `Core/Inc/FreeRTOSConfig.h`.

The kernel is licensed under the MIT license in [Source/LICENSE](Source/LICENSE).
