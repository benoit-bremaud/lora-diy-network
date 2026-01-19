# LoRa → LoRaWAN DIY Network (ESP32-S3)

This repository contains a two-phase DIY IoT network project:

- **Phase 1:** LoRa point-to-point (learning + prototyping)
- **Phase 2:** LoRaWAN infrastructure (scalable + production-oriented)

## Technical stack

- Target: **ESP32-S3**
- Framework: **ESP-IDF** (CMake + Kconfig)
- Language: **C++17**
- Architecture: **Clean Architecture + SOLID**

## Build (ESP-IDF)

```bash
cd firmware
idf.py set-target esp32s3
idf.py build
````

## Repository rules

* All code, comments, docs, diagrams and commit messages are written in **English**.
* Business logic must not depend on hardware specifics (**DIP enforced**).
