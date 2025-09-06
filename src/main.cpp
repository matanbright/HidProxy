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



#include <pico/stdlib.h>
#include <pico/time.h>
#include "components/button.hpp"
#include "logic/hid_dongle/hid_dongle_running.hpp"
#include "logic/hid_dongle/hid_dongle_resetting.hpp"
#include "logic/hid_dongle/hid_dongle_configurating.hpp"


enum class OperationMode
{
    CONFIGURATING,
    RESETTING,
    RUNNING
};

static constexpr uint32_t RESET_BUTTON_HOLD_DURATION_IN_MILLISECONDS = 5000;


static OperationMode get_operation_mode()
{
    OperationMode operation_mode = OperationMode::RUNNING;
    absolute_time_t start_time = get_absolute_time();
    if (Button::is_pressed())
        operation_mode = OperationMode::CONFIGURATING;
    while (Button::is_pressed())
    {
        absolute_time_t current_time = get_absolute_time();
        if (current_time - start_time >= RESET_BUTTON_HOLD_DURATION_IN_MILLISECONDS * 1000)
        {
            operation_mode = OperationMode::RESETTING;
            break;
        }
    }
    return operation_mode;
}

int main()
{
    sleep_ms(100);
    stdio_init_all();
    OperationMode operation_mode = get_operation_mode();
    while (true)
    {
        switch (operation_mode)
        {
            case OperationMode::CONFIGURATING:
            {
                HidDongleConfigurating::start();
                break;
            }
            case OperationMode::RESETTING:
            {
                HidDongleResetting::start();
                break;
            }
            case OperationMode::RUNNING:
            {
                HidDongleRunning::start();
                break;
            }
        }
        sleep_ms(1000);
        operation_mode = OperationMode::RUNNING;
    }
}
