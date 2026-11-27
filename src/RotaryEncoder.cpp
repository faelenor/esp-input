#include "esp_input/RotaryEncoder.h"

#include "driver/gpio.h"
#include "esp_log.h"

namespace esp_input
{
    namespace
    {
        constexpr const char* kTag = "RotaryEncoder";
    }

    RotaryEncoder::RotaryEncoder(int32_t pinA, int32_t pinB)
        : m_pinA(pinA), m_pinB(pinB)
    {
    }

    void RotaryEncoder::Initialize()
    {
        m_event = xEventGroupCreate();

        const gpio_config_t config = {
            .pin_bit_mask = (1ULL << m_pinA) | (1ULL << m_pinB),
            .mode         = GPIO_MODE_INPUT,
            .pull_up_en   = GPIO_PULLUP_ENABLE,
            .pull_down_en = GPIO_PULLDOWN_DISABLE,
            .intr_type    = GPIO_INTR_ANYEDGE, // Both edges required for 4x quadrature decoding
        };
        gpio_config(&config);

        const int32_t stateA = gpio_get_level(static_cast<gpio_num_t>(m_pinA));
        const int32_t stateB = gpio_get_level(static_cast<gpio_num_t>(m_pinB));
        m_lastEncoded = (stateA << 1) | stateB;

        // Another driver (e.g. touch controller) may already have installed the GPIO ISR service.
        const esp_err_t err = gpio_install_isr_service(0);
        if (err != ESP_OK && err != ESP_ERR_INVALID_STATE)
        {
            ESP_LOGE(kTag, "gpio_install_isr_service failed (%s)", esp_err_to_name(err));
            return;
        }

        gpio_isr_handler_add(static_cast<gpio_num_t>(m_pinA), IsrCallback, this);
        gpio_isr_handler_add(static_cast<gpio_num_t>(m_pinB), IsrCallback, this);
    }

    int32_t RotaryEncoder::GetPosition() const
    {
        return m_encoderCounter.load(std::memory_order_relaxed);
    }

    void RotaryEncoder::SetPosition(int32_t newPosition)
    {
        m_encoderCounter.store(newPosition, std::memory_order_relaxed);
    }

    bool RotaryEncoder::WaitForChange(uint32_t timeoutTicks)
    {
        const EventBits_t bits = xEventGroupWaitBits(m_event, 1, pdTRUE, pdFALSE, timeoutTicks);
        return bits != 0;
    }

    void RotaryEncoder::IsrCallback(void* arg)
    {
        static_cast<RotaryEncoder*>(arg)->HandleInterrupt();
    }

    // 4x quadrature state machine; emits one count per 4 transitions (1 detent).
    void RotaryEncoder::HandleInterrupt()
    {
        const int32_t stateA = gpio_get_level(static_cast<gpio_num_t>(m_pinA));
        const int32_t stateB = gpio_get_level(static_cast<gpio_num_t>(m_pinB));

        const int32_t currentEncoded = (stateA << 1) | stateB;
        const int32_t sum = (m_lastEncoded << 2) | currentEncoded;

        int32_t transition = 0;

        if (sum == 0b0010 || sum == 0b1011 || sum == 0b1101 || sum == 0b0100)
        {
            transition = 1;
        }

        if (sum == 0b0001 || sum == 0b0111 || sum == 0b1110 || sum == 0b1000)
        {
            transition = -1;
        }

        if (transition != 0)
        {
            m_transitionCounter += transition;

            if (m_transitionCounter >= 4 || m_transitionCounter <= -4)
            {
                m_encoderCounter.fetch_add(m_transitionCounter / 4, std::memory_order_relaxed);
                m_transitionCounter = 0;

                BaseType_t higherPriorityTaskWoken = pdFALSE;
                xEventGroupSetBitsFromISR(m_event, 1, &higherPriorityTaskWoken);
                portYIELD_FROM_ISR(higherPriorityTaskWoken);
            }
        }

        m_lastEncoded = currentEncoded;
    }
}
