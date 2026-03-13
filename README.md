# NXP Application Code Hub
[<img src="https://mcuxpresso.nxp.com/static/icon/nxp-logo-color.svg" width="100"/>](https://www.nxp.com)

## i.MX RT1180 based Holoscan Sensor Bridge (HSB)

These demonstrations showcase NXP's i.MX RT1180 microcontroller as a Holoscan Sensor Bridge (HSB) device, enabling high speed data communication from i.MX RT1180 to NVIDIA GPU using RoCEv2 (RDMA over Converged Ethernet) protocol.

This repository provides two different demo packages for two different i.MX RT1180 platforms:

1. **Motor Control Integrated HSB Demo for [FRDM-IMXRT1186](https://www.nxp.com/design/design-center/development-boards-and-designs/FRDM-IMXRT1186)**
   - Demo package: `frdm_imxrt1186_mc_hsb_demo`

2. **HSB Counter Demo for [MIMXRT1180-EVK](https://www.nxp.com/design/design-center/development-boards-and-designs/MIMXRT1180-EVK)**
   - Demo package: `evk_imxrt1189_counter_hsb_demo`

#### Boards: FRDM-IMXRT1186, MIMXRT1180-EVK
#### Categories: Motor Control, Networking, Industrial
#### Peripherals: ETHERNET, ADC, PWM, GPIO
#### Toolchains: VSCode, IAR

## Table of Contents
1. [Overview](#step1)
2. [High-level Implementation](#step2)
3. [More Documentation](#step3)
4. [Support](#step4)
5. [Release Notes](#step5)


## 1. Overview<a name="step1"></a>

### Motor Control Integrated HSB Demo for FRDM-IMXRT1186

![Motor Control Setup](images/setup_with_MC.png)

This demo implements a Motor Control application on the Cortex-M33 core and a Hololink/HSB application on the Cortex-M7 core. Real-time motor position data is transmitted from the Cortex-M33 to the Cortex-M7 via the Messaging Unit (MU), which facilitates inter-core communication between the two cores on the i.MX RT1180. The position data is then transferred directly to NVIDIA GPU memory over Ethernet using RDMA (Remote Direct Memory Access), enabling zero-copy, low-latency data transfer. This demo showcases an integrated Motor Control and HSB solution on the FRDM-RT1186, a compact development board for the i.MX RT1180, ideal for applications such as humanoid robotics.

### HSB Counter Demo for MIMXRT1180-EVK

![Counter Demo Setup](images/current_setup.png)

This demo runs Hololink/HSB application on the Cortex-M7 core with a complementary multicore trigger application on the Cortex-M33. In this configuration, the i.MX RT1180 transmits data packets from an incrementing counter (simulating sensor or motor control data) directly to GPU memory over Ethernet using RDMA (Remote Direct Memory Access), enabling zero-copy, low-latency data transfer. This demonstration establishes a foundation for real-time sensor-to-GPU pipelines applicable to robotics, autonomous vehicles, and industrial automation. Developers can utilize this example as a baseline framework to build custom applications that integrate with HSB to illustrate how embedded systems can leverage GPU compute capabilities with minimal latency overhead. This demo example is provided for MIMXRT1180-EVK which is equipped with connectivity for a highly integrated TSN (Time-Sensitive Networking) Ethernet switch.

## 2. High-level Implementation<a name="step2"></a>

On the i.MX RT1180 embedded side, a FreeRTOS-based implementation runs on the Cortex-M7 core with LwIP TCP/IP stack for network connectivity, implementing the Hololink protocol with device enumeration, UDP-based control channel for configuration, and RoCEv2 data channel that transmits the counter or motor control data. On the NVIDIA GPU side, a Holoscan framework application receives RDMA packets directly into GPU memory via a ConnectX NIC and provides real-time monitoring of received data.

## 3. More Documentation<a name="step3"></a>
For detailed setup instructions, hardware configuration, and build procedures, please consult the corresponding README.md file in each demo package:

- **Motor Control Integrated HSB Demo**: See `frdm_imxrt1186_mc_hsb_demo/README.md`
- **HSB Counter Demo**: See `evk_imxrt1189_counter_hsb_demo/README.md`

Each demo package contains specific information on:
- Hardware setup and connections
- Software build and deployment
- Running the demonstration


## 4. Support<a name="step4"></a>

#### Project Metadata

<!----- Boards ----->
[![Board badge](https://img.shields.io/badge/Board-FRDM&ndash;IMXRT1186-blue)](https://mcuxpresso.nxp.com/appcodehub?deviceFamily=imxrt)
[![Board badge](https://img.shields.io/badge/Board-MIMXRT1180&ndash;EVK-blue)](https://mcuxpresso.nxp.com/appcodehub?deviceFamily=imxrt)

<!----- Categories ----->
[![Category badge](https://img.shields.io/badge/Category-MOTOR%20CONTROL-yellowgreen)](https://mcuxpresso.nxp.com/appcodehub?category=motor_control)
[![Category badge](https://img.shields.io/badge/Category-NETWORKING-yellowgreen)](https://mcuxpresso.nxp.com/appcodehub?category=networking)
[![Category badge](https://img.shields.io/badge/Category-INDUSTRIAL-yellowgreen)](https://mcuxpresso.nxp.com/appcodehub?category=industrial)

<!----- Peripherals ----->
[![Peripheral badge](https://img.shields.io/badge/Peripheral-ETHERNET-yellow)](https://mcuxpresso.nxp.com/appcodehub?peripheral=ethernet)
[![Peripheral badge](https://img.shields.io/badge/Peripheral-ADC-yellow)](https://mcuxpresso.nxp.com/appcodehub?peripheral=adc)
[![Peripheral badge](https://img.shields.io/badge/Peripheral-PWM-yellow)](https://mcuxpresso.nxp.com/appcodehub?peripheral=pwm)
[![Peripheral badge](https://img.shields.io/badge/Peripheral-GPIO-yellow)](https://mcuxpresso.nxp.com/appcodehub?peripheral=gpio)

<!----- Toolchains ----->
[![Toolchain badge](https://img.shields.io/badge/Toolchain-VSCode-orange)](https://mcuxpresso.nxp.com/appcodehub?toolchain=vscode)
[![Toolchain badge](https://img.shields.io/badge/Toolchain-GCC-orange)](https://mcuxpresso.nxp.com/appcodehub?toolchain=gcc)
[![Toolchain badge](https://img.shields.io/badge/Toolchain-IAR-orange)](https://mcuxpresso.nxp.com/appcodehub?toolchain=iar)

Questions regarding the content/correctness of this example can be entered as Issues within this GitHub repository.

>**Warning**: For more general technical questions regarding NXP Microcontrollers and the difference in expected functionality, enter your questions on the [NXP Community Forum](https://community.nxp.com/)

[![Follow us on Youtube](https://img.shields.io/badge/Youtube-Follow%20us%20on%20Youtube-red.svg)](https://www.youtube.com/NXP_Semiconductors)
[![Follow us on LinkedIn](https://img.shields.io/badge/LinkedIn-Follow%20us%20on%20LinkedIn-blue.svg)](https://www.linkedin.com/company/nxp-semiconductors)
[![Follow us on Facebook](https://img.shields.io/badge/Facebook-Follow%20us%20on%20Facebook-blue.svg)](https://www.facebook.com/nxpsemi/)
[![Follow us on Twitter](https://img.shields.io/badge/X-Follow%20us%20on%20X-black.svg)](https://x.com/NXP)

## 5. Release Notes<a name="step5"></a>
| Version | Description / Update                           | Date                        |
|:-------:|------------------------------------------------|----------------------------:|
| 1.0     | Initial release on Application Code Hub        | March 13<sup>th</sup> 2026 |