#include "mcp79411.h"
#include "i2c.h"

#define RTC_ADDR (0x6FU << 1)
#define RTCSEC 0x00U
#define RTCWKDAY 0x03U
#define CONTROL 0x07U
#define ST 0x80U
#define OSCRUN 0x20U
#define PWRFAIL 0x10U
#define VBATEN 0x08U
#define EXTOSC 0x08U
#define IO_TIMEOUT_MS 50U
#define STOP_TIMEOUT_MS 100U
#define START_TIMEOUT_MS 1500U

static rtc_result_t read_regs(uint8_t reg, uint8_t *data, uint16_t size) {
    return HAL_I2C_Mem_Read(&hi2c1, RTC_ADDR, reg, I2C_MEMADD_SIZE_8BIT,
                            data, size, IO_TIMEOUT_MS) == HAL_OK
           ? RTC_OK : RTC_I2C_ERROR;
}

static rtc_result_t write_regs(uint8_t reg, uint8_t *data, uint16_t size) {
    return HAL_I2C_Mem_Write(&hi2c1, RTC_ADDR, reg, I2C_MEMADD_SIZE_8BIT,
                             data, size, IO_TIMEOUT_MS) == HAL_OK
           ? RTC_OK : RTC_I2C_ERROR;
}

static uint8_t to_bcd(uint8_t n) {
    return (uint8_t)(((n / 10U) << 4) | (n % 10U));
}

static bool from_bcd(uint8_t b, uint8_t *n) {
    unsigned high = b >> 4, low = b & 0x0FU;
    if (high > 9U || low > 9U) return false;
    *n = (uint8_t)(high * 10U + low);
    return true;
}

rtc_result_t rtc_get_snapshot(rtc_snapshot_t *snapshot) {
    if (!snapshot) return RTC_DEVICE_ERROR;
    uint8_t raw[7], year, hour;
    rtc_result_t result = read_regs(RTCSEC, raw, sizeof raw);
    if (result != RTC_OK) return result;

    rtc_snapshot_t data = {0};
    rtc_datetime_t *dt = &data.datetime;
    if (!from_bcd(raw[0] & 0x7FU, &dt->second) ||
        !from_bcd(raw[1] & 0x7FU, &dt->minute) ||
        !from_bcd(raw[4] & 0x3FU, &dt->day) ||
        !from_bcd(raw[5] & 0x1FU, &dt->month) ||
        !from_bcd(raw[6], &year)) return RTC_DEVICE_ERROR;

    // Support RTCs already configured in either 12- or 24-hour mode.
    if (raw[2] & 0x40U) {
        if (!from_bcd(raw[2] & 0x1FU, &hour) || hour < 1U || hour > 12U)
            return RTC_DEVICE_ERROR;
        dt->hour = (uint8_t)(hour % 12U + ((raw[2] & 0x20U) ? 12U : 0U));
    } else {
        if (!from_bcd(raw[2] & 0x3FU, &dt->hour)) return RTC_DEVICE_ERROR;
    }
    dt->year = (uint16_t)(2000U + year);
    dt->weekday = raw[3] & 0x07U;
    if (!rtc_datetime_valid(dt)) return RTC_DEVICE_ERROR;

    bool enabled = (raw[0] & ST) != 0;
    bool running = (raw[3] & OSCRUN) != 0;
    data.state = enabled != running ? RTC_ERROR :
                 running ? RTC_RUNNING : RTC_STOPPED;
    data.powerfail = (raw[3] & PWRFAIL) != 0;
    *snapshot = data;
    return RTC_OK;
}

static rtc_result_t wait_oscillator(bool running, uint32_t timeout) {
    uint32_t start = HAL_GetTick();
    do {
        uint8_t value;
        rtc_result_t result = read_regs(RTCWKDAY, &value, 1);
        if (result != RTC_OK) return result;
        if (((value & OSCRUN) != 0) == running) return RTC_OK;
        HAL_Delay(2);
    } while ((uint32_t)(HAL_GetTick() - start) < timeout);
    return RTC_DEVICE_ERROR;
}

rtc_result_t rtc_set_datetime(const rtc_datetime_t *dt) {
    if (!rtc_datetime_valid(dt)) return RTC_DEVICE_ERROR;
    uint8_t raw[7], control;
    rtc_result_t result = read_regs(CONTROL, &control, 1);
    if (result != RTC_OK) return result;
    // SDK-1.1M uses a crystal. Do not silently modify an external-clock setup.
    if (control & EXTOSC) return RTC_DEVICE_ERROR;
    result = read_regs(RTCSEC, raw, sizeof raw);
    if (result != RTC_OK) return result;
    uint8_t stopped_seconds = raw[0] & 0x7FU;
    result = write_regs(RTCSEC, &stopped_seconds, 1);
    if (result != RTC_OK) return result;
    result = wait_oscillator(false, STOP_TIMEOUT_MS);
    if (result != RTC_OK) return result;

    // Keep VBATEN as configured. Writing RTCWKDAY clears PWRFAIL in hardware.
    uint8_t values[7] = {
        to_bcd(dt->second), to_bcd(dt->minute), to_bcd(dt->hour),
        (uint8_t)((raw[3] & VBATEN) | dt->weekday),
        to_bcd(dt->day), to_bcd(dt->month), to_bcd((uint8_t)(dt->year - 2000U))
    };
    result = write_regs(RTCSEC, values, sizeof values);
    if (result != RTC_OK) return result;

    // Verify all writable time fields while the oscillator is stopped.
    result = read_regs(RTCSEC, raw, sizeof raw);
    if (result != RTC_OK) return result;
    static const uint8_t masks[7] = {0xFF, 0x7F, 0x7F, 0x0F, 0x3F, 0x1F, 0xFF};
    for (unsigned i = 0; i < 7U; ++i) {
        if ((raw[i] & masks[i]) != (values[i] & masks[i])) return RTC_DEVICE_ERROR;
    }
    uint8_t started_seconds = values[0] | ST;
    result = write_regs(RTCSEC, &started_seconds, 1);
    if (result != RTC_OK) return result;
    return wait_oscillator(true, START_TIMEOUT_MS);
}
