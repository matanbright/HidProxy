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



#include "led.hpp"


const GpioPin Led::gpio_pin__blue(
    GPIO_PIN_NUMBER__BLUE,
    INVERTED_LOGIC,
    GpioPin::Mode::OUTPUT
);

const GpioPin Led::gpio_pin__yellow(
    GPIO_PIN_NUMBER__YELLOW,
    INVERTED_LOGIC,
    GpioPin::Mode::OUTPUT
);

const GpioPin Led::gpio_pin__red(
    GPIO_PIN_NUMBER__RED,
    INVERTED_LOGIC,
    GpioPin::Mode::OUTPUT
);

Led::Color Led::color_in_use;

bool Led::is_blinking = false;

repeating_timer_t Led::blinking_timer;

void Led::turn_on(Color color)
{
    Behavior behavior = { color, 0 };
    turn_on(behavior);
}

void Led::turn_on(const Behavior& behavior)
{
    turn_off();
    Color color = behavior.color;
    uint32_t blink_duration_in_milliseconds = behavior.blink_duration_in_milliseconds;
    color_in_use = color;
    const GpioPin& gpio_pin_in_use = get_gpio_pin_in_use();
    gpio_pin_in_use.set_state(true);
    if (blink_duration_in_milliseconds > 0)
        start_blinking(blink_duration_in_milliseconds);
}

void Led::turn_off()
{
    stop_blinking();
    gpio_pin__blue.set_state(false);
    gpio_pin__yellow.set_state(false);
    gpio_pin__red.set_state(false);
}

const GpioPin& Led::get_gpio_pin_in_use()
{
    switch (color_in_use)
    {
        case Color::BLUE:
        default:
        {
            return gpio_pin__blue;
        }
        case Color::YELLOW:
        {
            return gpio_pin__yellow;
        }
        case Color::RED:
        {
            return gpio_pin__red;
        }
    }
}

void Led::start_blinking(uint32_t blink_duration_in_milliseconds)
{
    if (is_blinking)
        return;
    is_blinking = true;
    add_repeating_timer_ms(
        blink_duration_in_milliseconds,
        [](repeating_timer_t* rt)
        {
            const GpioPin& gpio_pin_in_use = get_gpio_pin_in_use();
            gpio_pin_in_use.set_state(!gpio_pin_in_use.is_enabled());
            return true;
        },
        nullptr,
        &blinking_timer
    );
}

void Led::stop_blinking()
{
    if (!is_blinking)
        return;
    cancel_repeating_timer(&blinking_timer);
    is_blinking = false;
}
