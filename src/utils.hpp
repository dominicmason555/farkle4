#pragma once

#include <stdint.h>

/**
 * Returns the gampad byte except only bits that are newly pressed since the
 * last call with `update=true`, so call with `update=true` every frame.
 **/
inline uint8_t
gamepad_rising(const uint8_t* gamepad, const bool update = false)
{
    static uint8_t gamepad_last = *gamepad;
    const uint8_t gamepad_now = *gamepad;
    const uint8_t gamepad_rise = gamepad_now & ~gamepad_last;
    if (update) {
        gamepad_last = gamepad_now;
    }
    return gamepad_rise;
}

constexpr uint8_t
ms_digit(const uint32_t number)
{
    uint32_t num = number;
    while (num >= 10U) {
        num /= 10U;
    }
    return static_cast<uint8_t>(num);
}

/**
 * Returns the number of decimal digits in a number.
 **/
constexpr uint8_t
num_digits(const uint32_t number)
{
    uint32_t num = number;
    uint8_t res = 0;
    while (num >= 10U) {
        num /= 10U;
        res++;
    }
    return res;
}

/**
 * Writes an unsigned number into a given buffer in decimal.
 * Assumes `number` is less than 255 digits long in decimal.
 **/
constexpr uint32_t
num2str(char buf[], const uint32_t buf_len, const uint32_t number)
{
    uint32_t num = number;
    uint32_t written = 0U;
    uint8_t length = num_digits(number);
    if ((length + 1U) < buf_len) {
        if (num == 0) {
            buf[written] = '0';
            written++;
        } else {
            while ((num > 0U) && (written < buf_len - 1U)) {
                buf[length--] = '0' + (num % 10U);
                num /= 10;
                written++;
            }
        }
    } else if (buf_len > 1U) {
        buf[0] = 'X'; // Placeholder if the number is too big
        written++;
    }
    if (buf_len > 0U) {
        buf[written] = 0U;
    }
    return written;
}
