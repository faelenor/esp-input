// Minimal ESP-IDF example wiring two debounced GPIO buttons and a 4x quadrature
// rotary handwheel encoder using esp-input.

#include "esp_input/HwButtons.h"
#include "esp_input/RotaryEncoder.h"

#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

namespace
{
    constexpr const char* kTag = "InputDemo";
    constexpr int32_t kButton1Pin = 51;
    constexpr int32_t kButton2Pin = 52;
    constexpr int32_t kEncPinA    = 49;
    constexpr int32_t kEncPinB    = 50;
}

extern "C" void app_main(void)
{
    esp_input::HwButtons::Init({kButton1Pin, kButton2Pin});
    esp_input::RotaryEncoder::Init(kEncPinA, kEncPinB);

    int32_t lastPos = esp_input::RotaryEncoder::Get().GetPosition();
    bool lastBtn[2] = {false, false};

    ESP_LOGI(kTag, "Listening on buttons (%ld, %ld) and encoder (%ld, %ld)",
             static_cast<long>(kButton1Pin), static_cast<long>(kButton2Pin),
             static_cast<long>(kEncPinA), static_cast<long>(kEncPinB));

    for (;;)
    {
        auto& buttons = esp_input::HwButtons::Get();
        buttons.Update();

        for (uint32_t i = 0; i < 2; ++i)
        {
            const bool pressed = buttons.IsPressed(i);
            if (pressed != lastBtn[i])
            {
                lastBtn[i] = pressed;
                ESP_LOGI(kTag, "Button %u %s", static_cast<unsigned>(i), pressed ? "PRESSED" : "RELEASED");
            }
        }

        const int32_t pos = esp_input::RotaryEncoder::Get().GetPosition();
        if (pos != lastPos)
        {
            ESP_LOGI(kTag, "Encoder pos=%ld (delta=%+ld)",
                     static_cast<long>(pos), static_cast<long>(pos - lastPos));
            lastPos = pos;
        }

        vTaskDelay(pdMS_TO_TICKS(10));
    }
}
