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



#include "button.hpp"
#include <pico/time.h>


const GpioPin Button::gpio_pin(
    GPIO_PIN_NUMBER,
    INVERTED_LOGIC,
    (PULL_UP_INPUT ? GpioPin::Mode::INPUT_PULLUP : GpioPin::Mode::INPUT)
);

bool Button::was_last_pressed = false;

uint64_t Button::last_state_change_time = 0;

bool Button::is_pressed()
{
    absolute_time_t current_time = get_absolute_time();
    if (current_time - last_state_change_time < DEBOUNCE_DURATION_IN_MILLISECONDS * 1000)
        return was_last_pressed;
    bool is_pressed = gpio_pin.is_enabled();
    if (is_pressed != was_last_pressed)
    {
        was_last_pressed = is_pressed;
        last_state_change_time = current_time;
    }
    return is_pressed;
}

uint16_t Button::get_press_count(uint32_t inactivity_duration_in_milliseconds)
{
    while (!Button::is_pressed());
    uint16_t button_press_count = 1;
    bool was_last_pressed = true;
    absolute_time_t last_press_time = get_absolute_time();
    while (true)
    {
        absolute_time_t current_time = get_absolute_time();
        if (current_time - last_press_time >= inactivity_duration_in_milliseconds * 1000)
            break;
        bool is_pressed = Button::is_pressed();
        if (is_pressed != was_last_pressed)
        {
            was_last_pressed = is_pressed;
            if (is_pressed)
            {
                last_press_time = current_time;
                button_press_count++;
            }
        }
    }
    return button_press_count;
}
