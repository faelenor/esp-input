# esp-input

Lightweight, zero-dependency ESP-IDF C++20 input drivers for physical panel controls:
- **`esp_input::HwButtons`**: active-low internal-pullup GPIO button bank with configurable per-button debounce via `esp_timer`.
- **`esp_input::RotaryEncoder`**: interrupt-driven 4x quadrature rotary encoder (1 count per detent) with lock-free atomic position and FreeRTOS `EventGroup` wakeup.

## Usage
Include as an ESP-IDF component (or add `libs/esp-input/include` and `libs/esp-input/src/*.cpp` to your build):
```cpp
#include "esp_input/HwButtons.h"
#include "esp_input/RotaryEncoder.h"

esp_input::HwButtons::Init({51, 52});
esp_input::RotaryEncoder::Init(49, 50);
```
