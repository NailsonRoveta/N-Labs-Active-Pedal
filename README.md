<p align="center">
  <img src="./SimHub-Plugin/NLabsLogo.png" width="350">
</p>

# N-Labs Active Pedal Suite 🇧🇷

**DIY Active Brake Pedal System for Sim Racing**

Developed by **Nailson Roveta — Brazil**

---
> [!WARNING]
> **DIY PROJECT — SAFETY WARNING**
>
> The N-Labs Active Pedal Suite is an experimental DIY
> project intended exclusively for experienced individuals
> with adequate knowledge of electronics, mechanics,
> electrical systems and motor control.
>
> This project is not a certified commercial product.
> Incorrect assembly, configuration or operation may
> cause personal injury or equipment damage.
>
> Assembly, modifications and operation are performed
> entirely at the user's own risk and responsibility.
>
> Appropriate electrical protection, mechanical safety
> devices and a physical emergency stop system are
> essential.
>
> Always physically disconnect motor power before
> calibration, maintenance or configuration changes.
>
> The project is provided AS IS, without warranty,
> to the extent permitted by applicable law.

> [!WARNING]
> **PROJETO DIY — AVISO DE SEGURANÇA**
>
> O N-Labs Active Pedal Suite é um projeto experimental
> do tipo faça você mesmo (DIY), destinado exclusivamente
> a pessoas experientes, com conhecimentos adequados
> em eletrônica, mecânica, sistemas elétricos e
> controle de motores.
>
> Este projeto não é um produto comercial certificado.
> A montagem, configuração ou operação incorreta pode
> causar lesões físicas ou danos aos equipamentos.
>
> A montagem, as modificações e a utilização são
> realizadas inteiramente por conta e risco do usuário,
> sob sua própria responsabilidade.
>
> É indispensável utilizar proteções elétricas adequadas,
> dispositivos de segurança mecânica e um sistema
> físico de desligamento de emergência.
>
> Desconecte fisicamente a alimentação do motor antes
> de realizar calibrações, manutenções ou alterações
> de configuração.
>
> O projeto é fornecido no estado em que se encontra,
> sem garantias, nos limites da legislação aplicável.
> 
## Current Stable Version

| Component | Version |
|---|---|
| N-Labs SimHub Plugin | V1.4.29 |
| ESP32-S3 Firmware | V8.2 |
| SimHub | 9.11.1 |

## Downloads

[⬇️ Download N-Labs Active Pedal Suite](https://github.com/NailsonRoveta/N-Labs-Active-Pedal/releases/latest)


## About the Project

N-Labs Active Pedal Suite is a DIY sim racing pedal system based on the ESP32-S3, featuring an active motor-driven brake pedal and passive accelerator and clutch pedals.

The system integrates with SimHub through a dedicated plugin, providing customizable pedal response, real-time telemetry and ABS feedback.
## Video Demonstration / Demonstração em Vídeo

<p align="center">
  <a href="https://www.youtube.com/watch?v=plloKBoh10g">
    <img src="https://img.youtube.com/vi/plloKBoh10g/hqdefault.jpg" width="600" alt="N-Labs Active Pedal Demonstration">
  </a>
</p>

<p align="center">
  <b>▶️ Click on the image to watch the video on YouTube</b>
  <br>
  Clique na imagem para assistir ao vídeo no YouTube.
</p>
## Main Features

- Active motor-driven brake pedal
- Customizable brake force curve
- Adjustable pedal position and travel
- Adjustable preload, damping and friction
- Motor PWM and proportional gain adjustment
- ABS feedback and standalone ABS simulator
- Accelerator response curve
- Adjustable clutch bite point
- Pedal calibration and dead zones
- Real-time telemetry for all three pedals
- Four driving profiles
- Automatic vehicle profile association
- Persistent configuration storage on ESP32-S3
- Multilingual SimHub interface
- Native USB HID joystick support

### Arduino IDE Settings / Configurações do Arduino IDE

| Parameter / Parâmetro | Setting / Configuração |
|---|---|
| Board | ESP32S3 Dev Module |
| USB CDC On Boot | Disabled |
| CPU Frequency | 240MHz (WiFi) |
| Core Debug Level | None |
| USB DFU On Boot | Disabled |
| Erase All Flash Before Sketch Upload | Disabled |
| Events Run On | Core 1 |
| Flash Mode | QIO 80MHz |
| Flash Size | 4MB (32Mb) |
| JTAG Adapter | Disabled |
| Arduino Runs On | Core 1 |
| USB Firmware MSC On Boot | Disabled |
| Partition Scheme | Default 4MB with spiffs (1.2MB APP/1.5MB SPIFFS) |
| PSRAM | Disabled |
| Upload Mode | UART0 / Hardware CDC |
| Upload Speed | 921600 |
| USB Mode | USB-OTG (TinyUSB) |
| Zigbee Mode | Disabled |

> [!IMPORTANT]
> USB-OTG (TinyUSB) mode is required for native
> USB HID joystick functionality.
>
> O modo USB-OTG (TinyUSB) é necessário para
> o funcionamento do joystick USB HID nativo.
>
> Always physically disconnect motor power
> before uploading firmware.
>
> Sempre desconecte fisicamente a alimentação
> do motor antes de gravar o firmware.
## Hardware

- ESP32-S3 N16R8 with dual USB-C
- IBT-2 BTS7960 motor driver
- ADS1220 24-bit ADC
- AS5600 magnetic position sensor
- 2 x HX711 load cell amplifiers
- Brake, accelerator and clutch load cells
- DC motor and compatible power supply

## Driving Profiles

- Formula 1
- GT3 / Prototypes
- Rally / Drift
- Road Car

## Documentation

- Portuguese User Manual
- English User Manual
- Installation and configuration guide
- Electrical wiring diagrams

Documentation and release files are being prepared for publication.

## Project Status

- Firmware: Functional
- SimHub Plugin: Functional
- Active Brake Pedal: Prototype tested
- Accelerator and Clutch: Functional
- Custom PCB: Under development

## Safety Warning

This project involves a powered mechanical actuator.

Always physically disconnect motor power before applying settings, calibrating or modifying the system.

Use appropriate electrical protection, mechanical safeguards and an emergency power disconnect.

## License / Licença

Copyright © 2026 Nailson Roveta — N-Labs, Brazil 🇧🇷

This project is licensed under the
**N-Labs Non-Commercial License V1.0**.

- Free for personal and educational use.
- Modifications are permitted.
- Distributed modifications must include the corresponding source code.
- Commercial use requires prior written authorization.
- Original authorship and safety warnings must be preserved.
- N-Labs brand and visual identity are reserved.
- Provided as is, without warranty.

### Full license / Licença completa

- [English — License](LICENSE)
- [Português — Licença](LICENSE_PT-BR.md)

## Author

**Nailson Roveta**

N-Labs — Brazil 🇧🇷

Developed with passion for electronics, technology and sim racing.
## Firmware Dependencies / Dependências do Firmware

The firmware V8.2 was successfully compiled using
the following development environment:

O firmware V8.2 foi compilado com sucesso utilizando
o seguinte ambiente de desenvolvimento:

| Component / Componente | Version / Versão |
|---|---|
| Arduino IDE | 2.3.11 |
| ESP32 by Espressif Systems | 3.3.12 |
| AS5600 Library | 0.6.7 |
| HX711 Arduino Library | 0.7.5 |

### External Libraries / Bibliotecas Externas

- [AS5600 - Rob Tillaart](https://github.com/RobTillaart/AS5600)
- [HX711 - bogde](https://github.com/bogde/HX711)

### Board / Placa

ESP32S3 Dev Module

The SPI, Wire, Preferences and USB libraries
are included in the ESP32 board package.

As bibliotecas SPI, Wire, Preferences e USB
estão incluídas no pacote de placas ESP32.
## Modular Hardware / Hardware Modular

The N-Labs Active Pedal Suite uses commercially available
electronic modules and does not require a dedicated PCB.

Users are free to develop their own electronic assembly,
PCB layout and enclosure, provided that the electrical
connections and safety requirements are respected.

A dedicated N-Labs PCB may be developed and released
in the future as an optional accessory.

---

O N-Labs Active Pedal Suite utiliza módulos eletrônicos
disponíveis comercialmente e não necessita de uma
placa de circuito impresso (PCB) dedicada.

Os usuários têm liberdade para desenvolver sua própria
montagem eletrônica, placa de circuito impresso e caixa,
desde que sejam respeitadas as conexões elétricas e
os requisitos de segurança do projeto.

Uma PCB dedicada N-Labs poderá ser desenvolvida e
disponibilizada futuramente como um acessório opcional.
## Mechanical Assembly

![N-Labs Active Pedal](./desenho_tecnico.png)

*Illustrative mechanical drawing. Dimensions must be verified before manufacturing.*
---

## SimHub Plugin Interface

N-Labs Active Pedal V1.4.29

### Brake - Force Curve

Customizable brake force curve.

![Brake Curve](Screenshots/Brake_curve.png)

### Brake - Motor Configuration

Active brake motor configuration and adjustments.

![Brake Motor](Screenshots/Brake_motor.png)

### Brake - ABS Feedback

ABS feedback configuration and real-time graph.

![Brake ABS](Screenshots/Brake_ABS.png)

### Throttle

Accelerator pedal configuration and calibration.

![Throttle](Screenshots/Throttle.png)

### Clutch

Clutch pedal configuration and calibration.

![Clutch](Screenshots/Clutch.png)

### Real-Time Telemetry

Real-time monitoring of all three pedals.

![Telemetry](Screenshots/Telemetry.png)

---
