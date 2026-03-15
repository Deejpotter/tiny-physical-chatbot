# References

## Datasheets & Product Pages

- [ESP32-WROOM-32D Datasheet (Espressif)](https://documentation.espressif.com/esp32-wroom-32d_esp32-wroom-32u_datasheet_en.pdf)
- [ESP32 DevKitC Pinout Reference (Espressif Docs)](https://docs.espressif.com/projects/esp-idf/en/latest/esp32/hw-reference/esp32/get-started-devkitc.html)
- [ESP32 DevKitC — Maker Store](https://www.makerstore.com.au/product/esp32-development-board/)
- [HC-SR04 Ultrasonic Sensor — Maker Store](https://www.makerstore.com.au/product/robo-sensor-hc-sr04/)
- [DFPlayer Mini — DFRobot Official Wiki](https://wiki.dfrobot.com/DFPlayer_Mini_SKU_DFR0299)
- [DFPlayer Mini — DFRobot Store](https://www.dfrobot.com/product-1121.html)
- [TP4056 3.7V USB/Solar Charger Module — Maker Store](https://www.makerstore.com.au/product/mb-elc-pv-tp4056/)
- [5.5V 0.5W Solar Panel Module — Maker Store](https://www.makerstore.com.au/product/mb-elc-pv-5d5v-0d5w/)
- [Single 18650 Holder with Switch — Maker Store](https://www.makerstore.com.au/product/mb-elc-bh-18650-single-sw/)
- [ESP32-DevKitC V4 User Guide (Power Supply Options) — Espressif](https://docs.espressif.com/projects/esp-dev-kits/en/latest/esp32/esp32-devkitc/user_guide.html#power-supply-options)
- [USB, DC and Solar LiPo Charger (load sharing reference) — Adafruit](https://learn.adafruit.com/usb-dc-and-solar-lipoly-charger)

## Tutorials & Community Projects

- [DFPlayer Mini with ESP32 — ArduinoYard (wiring + code)](https://arduinoyard.com/dfplayer-mini-with-esp32/)
- [DFPlayer Mini + ESP32 Doorbell Project — Hackster.io](https://projecthub.arduino.cc/tliero/wifi-doorbell-with-esp32-and-dfplayer-023f33)
- [ESP32 AI TTS with Wit.ai — Hackster.io](https://www.hackster.io/ElectroScopeArchive/ai-powered-esp32-text-to-speech-for-diy-voice-devices-42bf7b)
- [ElatoAI — OpenAI Realtime API on ESP32 (OpenAI Cookbook)](https://developers.openai.com/cookbook/examples/voice_solutions/running_realtime_api_speech_on_esp32_arduino_edge_runtime_elatoai)
- [ElatoAI GitHub Repository](https://github.com/akdeb/ElatoAI)
- [PlatformIO ESP32 Board Reference — PlatformIO Docs](https://docs.platformio.org/en/latest/boards/espressif32/esp32dev.html)
- [Power ESP32/ESP8266 with Solar Panels (battery + monitoring workflow) — Random Nerd Tutorials](https://randomnerdtutorials.com/power-esp32-esp8266-solar-panels-battery-level-monitoring/)

## Docsify (Documentation Framework)

- [Docsify Official Docs](https://docsify.js.org)
- [Docsify Themes](https://docsify.js.org/#/themes)
- [Docsify Search Plugin](https://docsify.js.org/#/plugins?id=full-text-search)

## AI Frameworks for ESP32 (Research)

### Espressif Speech Stack

- [ESP-SR User Guide (ESP32)](https://docs.espressif.com/projects/esp-sr/en/latest/esp32/index.html)
- [ESP-SR Getting Started (ESP32)](https://docs.espressif.com/projects/esp-sr/en/latest/esp32/getting_started/readme.html)
- [ESP-SR GitHub Repository](https://github.com/espressif/esp-sr)
- [ESP-Skainet (voice assistant framework)](https://github.com/espressif/esp-skainet)

### TinyML / Inference Runtimes

- [TensorFlow Lite Micro (upstream)](https://github.com/tensorflow/tflite-micro)
- [Espressif TensorFlow Lite Micro component](https://github.com/espressif/esp-tflite-micro)
- [ESP-NN optimized kernels (Espressif)](https://github.com/espressif/esp-nn)

### Camera / Vision

- [ESP32 Camera Driver (esp32-camera)](https://github.com/espressif/esp32-camera)
- [ESP32 Camera component registry page](https://components.espressif.com/components/espressif/esp32-camera)

### Rapid Prototyping Toolchains

- [Edge Impulse ESP32 standalone inferencing example](https://github.com/edgeimpulse/example-standalone-inferencing-espressif-esp32)
- [Edge Impulse C++ deployment guide](https://docs.edgeimpulse.com/hardware/deployments/run-cpp)

### Audio Pipeline Utilities

- [Arduino Audio Tools](https://github.com/pschatzmann/arduino-audio-tools)

### Notes for This Project

- ESP-SR / ESP-Skainet provide wake-word, VAD, and command recognition tuned for Espressif chips.
- esp-tflite-micro + ESP-NN is the strongest path for custom quantized models on ESP32.
- esp32-camera docs explicitly warn that non-JPEG high-resolution capture strains PSRAM/CPU; plan around JPEG or lower resolution for reliability.
- Edge Impulse is useful for fast model prototyping/export, then can be wrapped in this repo's pure C++ `lib/` pattern.
