/*
 * MIT License
 * 
 * Copyright © 2025 Matan Brightbert.
 * 
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 * 
 * The above copyright notice and this permission notice shall be included in all
 * copies or substantial portions of the Software.
 * 
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 * SOFTWARE.
 */



#pragma once

#include <cinttypes>
#include <pico/stdlib.h>
#include "gpio_pin.hpp"


class Button
{
    private:
        static constexpr uint8_t GPIO_PIN_NUMBER = 5;
        static constexpr bool INVERTED_LOGIC = true;
        static constexpr bool PULL_UP_INPUT = true;
        static constexpr uint32_t DEBOUNCE_DURATION_IN_MILLISECONDS = 50;

    private:
        static const GpioPin gpio_pin;
        static bool was_last_pressed;
        static absolute_time_t last_state_change_time;

    public:
        static bool is_pressed();
        static uint16_t get_press_count(uint32_t inactivity_duration_in_milliseconds);
    
    private:
        Button() = delete;
        ~Button() = delete;
};
