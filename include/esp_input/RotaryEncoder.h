#pragma once

#include <atomic>
#include <cassert>
#include <cstdint>
#include <optional>

#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"

namespace esp_input
{
    // Interrupt-driven 4x quadrature rotary encoder driver (1 count per detent) with
    // lock-free atomic position and FreeRTOS EventGroup wakeup.
    class RotaryEncoder
    {
    public:
        RotaryEncoder(int32_t pinA, int32_t pinB);
        RotaryEncoder(const RotaryEncoder&) = delete;
        RotaryEncoder& operator=(const RotaryEncoder&) = delete;

        static void Init(int32_t pinA, int32_t pinB)
        {
            auto& inst = Storage();
            assert(!inst.has_value());
            inst.emplace(pinA, pinB);
            inst->Initialize();
        }

        static RotaryEncoder& Get()
        {
            auto& inst = Storage();
            assert(inst.has_value());
            return *inst;
        }

        // Call once after constructing a direct (non-singleton) instance.
        void Initialize();

        [[nodiscard]] int32_t GetPosition() const;
        void SetPosition(int32_t newPosition);

        bool WaitForChange(uint32_t timeoutTicks = portMAX_DELAY);

    private:
        static_assert(std::atomic<int32_t>::is_always_lock_free);

        int32_t m_pinA;
        int32_t m_pinB;

        // Shared between ISR and task context (lock-free atomic for dual-core ISR safety).
        std::atomic<int32_t> m_encoderCounter{0};
        int32_t m_lastEncoded = 0;
        int32_t m_transitionCounter = 0;

        EventGroupHandle_t m_event = nullptr;

        void IRAM_ATTR HandleInterrupt();
        static void IRAM_ATTR IsrCallback(void* arg);

        static std::optional<RotaryEncoder>& Storage()
        {
            static std::optional<RotaryEncoder> instance;
            return instance;
        }
    };
}
