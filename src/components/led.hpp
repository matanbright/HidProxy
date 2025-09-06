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


class Led
{
    public:
        enum class Color
        {
            BLUE,
            YELLOW,
            RED
        };
        struct Behavior
        {
            const Color color;
            const uint32_t blink_duration_in_milliseconds;
        };

    private:
        static constexpr uint8_t GPIO_PIN_NUMBER__BLUE = 2;
        static constexpr uint8_t GPIO_PIN_NUMBER__YELLOW = 3;
        static constexpr uint8_t GPIO_PIN_NUMBER__RED = 4;
        static constexpr bool INVERTED_LOGIC = false;

    private:
        static const GpioPin gpio_pin__blue;
        static const GpioPin gpio_pin__yellow;
        static const GpioPin gpio_pin__red;
        static Color color_in_use;
        static bool is_blinking;
        static repeating_timer_t blinking_timer;

    public:
        static void turn_on(Color color);
        static void turn_on(const Behavior& behavior);
        static void turn_off();
    private:
        static const GpioPin& get_gpio_pin_in_use();
        static void start_blinking(uint32_t blink_duration_in_milliseconds);
        static void stop_blinking();
    
    private:
        Led() = delete;
        ~Led() = delete;
};
