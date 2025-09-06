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



#include "gpio_pin.hpp"
#include <hardware/gpio.h>


GpioPin::GpioPin(uint8_t number, bool inverted, Mode mode, bool enable) :
    number(number),
    inverted(inverted)
{
    gpio_init(number);
    set_mode(mode);
    set_state(enable);
}

GpioPin::~GpioPin()
{
    set_mode(DEFAULT_MODE);
    gpio_deinit(number);
}

void GpioPin::set_mode(Mode mode) const
{
    gpio_set_dir(number, (mode == Mode::OUTPUT));
    if (mode == Mode::INPUT_PULLUP)
        gpio_pull_up(number);
    else
        gpio_disable_pulls(number);
}

bool GpioPin::is_enabled() const
{
    return gpio_get(number) ^ inverted;
}

void GpioPin::set_state(bool enabled) const
{
    gpio_put(number, enabled ^ inverted);
}
