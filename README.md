# esp-input

[![ESP-IDF](https://img.shields.io/badge/ESP--IDF-5.x-blue.svg)](#integration)
[![C++20](https://img.shields.io/badge/C%2B%2B-20-blue.svg)](#integration)
[![Dependencies](https://img.shields.io/badge/dependencies-ESP--IDF%20only-brightgreen.svg)](#key-features)

Lightweight, zero-external-dependency ESP-IDF C++20 input drivers for physical panel controls: debounced GPIO button banks and interrupt-driven 4x quadrature rotary encoders.

```mermaid
flowchart LR
    GPIO["GPIO Pins (Active-Low Pullups)"] --> Btn["esp_input::HwButtons (esp_timer debounce)"]
    Quad["Quadrature A / B Pins"] --> ISR["GPIO ISR (4x Gray-code table)"]
    ISR --> Enc["esp_input::RotaryEncoder (atomic pos + EventGroup)"]
```

---

## Key Features

- **`esp_input::HwButtons`** — active-low internal-pullup GPIO button bank with configurable per-button debounce via `esp_timer` (`Update()` + `IsPressed(index)`).
- **`esp_input::RotaryEncoder`** — interrupt-driven 4x quadrature decoder (1 count per detent) with lock-free atomic position reads and FreeRTOS `EventGroup` wakeup for low-latency handwheel tasks.
- **No external dependencies** — uses only `esp_driver_gpio`, `esp_timer`, and FreeRTOS.

## Quick Start

```cpp
#include "esp_input/HwButtons.h"
#include "esp_input/RotaryEncoder.h"

// Initialize once at boot
esp_input::HwButtons::Init({51, 52});     // button GPIO pins
esp_input::RotaryEncoder::Init(49, 50);   // encoder A/B GPIO pins

// Poll buttons and read encoder deltas in your main or input loop
esp_input::HwButtons::Get().Update();
const bool pressed = esp_input::HwButtons::Get().IsPressed(0);
const int32_t pos  = esp_input::RotaryEncoder::Get().GetPosition();
```

## Examples

- **[`examples/buttons_and_encoder.cpp`](examples/buttons_and_encoder.cpp)** — complete ESP-IDF `app_main()` logging debounced button press/release edges and quadrature encoder deltas.

## Integration

Add as an ESP-IDF component (includes `CMakeLists.txt` and `idf_component.yml`), or include `include/` and `src/*.cpp` in your project's `CMakeLists.txt`.
