#pragma once

#include <cassert>
#include <cstdint>
#include <initializer_list>
#include <optional>
#include <vector>

namespace esp_input
{
    // Debounced active-low GPIO button bank (polled in Update() using esp_timer).
    class HwButtons
    {
    public:
        explicit HwButtons(std::initializer_list<const uint8_t> pins, uint32_t debounceMs = 50);
        HwButtons(const HwButtons&) = delete;
        HwButtons& operator=(const HwButtons&) = delete;

        static void Init(std::initializer_list<const uint8_t> pins, uint32_t debounceMs = 50)
        {
            auto& inst = Storage();
            assert(!inst.has_value());
            inst.emplace(pins, debounceMs);
        }

        static HwButtons& Get()
        {
            auto& inst = Storage();
            assert(inst.has_value());
            return *inst;
        }

        void Update();

        [[nodiscard]] bool IsPressed(uint32_t index) const
        {
            assert(index < m_buttonStates.size());
            return m_buttonStates[index].pressed;
        }

        [[nodiscard]] size_t Count() const { return m_buttonStates.size(); }

    private:
        struct ButtonState
        {
            uint8_t  pin;
            bool     pressed = false;
            bool     lastState = false;
            uint32_t lastChangeTime = 0;
        };

        uint32_t m_debounceMs = 50;
        std::vector<ButtonState> m_buttonStates;

        static std::optional<HwButtons>& Storage()
        {
            static std::optional<HwButtons> instance;
            return instance;
        }
    };
}
