#include "esp_input/HwButtons.h"

#include "driver/gpio.h"
#include "esp_timer.h"

namespace esp_input
{
    HwButtons::HwButtons(std::initializer_list<const uint8_t> pins, uint32_t debounceMs)
        : m_debounceMs(debounceMs)
    {
        m_buttonStates.reserve(pins.size());

        for (auto pin : pins)
        {
            m_buttonStates.emplace_back().pin = pin;

            // Polled in Update(); buttons are active-low with internal pull-ups.
            const gpio_config_t config = {
                .pin_bit_mask = 1ULL << pin,
                .mode         = GPIO_MODE_INPUT,
                .pull_up_en   = GPIO_PULLUP_ENABLE,
                .pull_down_en = GPIO_PULLDOWN_DISABLE,
                .intr_type    = GPIO_INTR_DISABLE,
            };
            gpio_config(&config);
        }
    }

    void HwButtons::Update()
    {
        const auto t = static_cast<uint32_t>(esp_timer_get_time() / 1000);

        for (auto& buttonState : m_buttonStates)
        {
            const bool pressed = gpio_get_level(static_cast<gpio_num_t>(buttonState.pin)) == 0;

            if (pressed != buttonState.lastState)
            {
                buttonState.lastChangeTime = t;
                buttonState.lastState = pressed;
            }
            else if (t - buttonState.lastChangeTime >= m_debounceMs)
            {
                buttonState.pressed = pressed;
            }
        }
    }
}
