# NXP Application Code Hub
[<img src="https://mcuxpresso.nxp.com/static/icon/nxp-logo-color.svg" width="100"/>](https://www.nxp.com)

## FRDM-IMXRT1186 Holoscan Sensor Bridge with PMSM Motor Control

This demonstration showcases NXP's i.MX RT1186 microcontroller as a Holoscan Sensor Bridge (HSB) device with integrated PMSM motor control, enabling high speed data communication from i.MX RT1186 to an NVIDIA GPU using RoCEv2 (RDMA over Converged Ethernet) protocol.

On the i.MX RT1186 embedded side, the Cortex-M33 core runs a PMSM Field-Oriented Control (FOC) loop with encoder feedback, and communicates the motor's real-time position to the Cortex-M7 core via the Message Unit (MU) peripheral. The Cortex-M7 core runs a FreeRTOS-based implementation with LwIP TCP/IP stack for network connectivity, implementing the Hololink protocol with device enumeration, UDP-based control channel for configuration, and RoCEv2 data channel that transmits the motor position data directly to GPU memory over Ethernet using RDMA, enabling zero-copy, low-latency data transfer. On the NVIDIA GPU side, a Holoscan framework application receives RDMA packets directly into GPU memory via a ConnectX NIC and provides real-time monitoring of received data, packet counts, and data rates.

A counter-only demo mode (`HSB_DEMO_MODE=1`) is available in `hololink_freertos.c` for testing the HSB data path without motor hardware.

**Peripherals used:** ADC, PWM, Encoder (EQDC), LPUART, Ethernet (NETC), MU, GPIO

![Setup with Motor Control](images/setup_with_MC.png)

#### Boards: FRDM-IMXRT1186
#### Categories: Motor Control, Networking, Industrial
#### Peripherals: ETHERNET, PWM, ADC, ENCODER
#### Toolchains: MCUXpresso (GCC)

## Table of Contents
1. [Software](#step1)
2. [Hardware](#step2)
3. [Setup](#step3)
4. [Results](#step4)
5. [FAQs](#step5)
6. [Support](#step6)
7. [Release Notes](#step7)

## 1. Software<a name="step1"></a>

### Requirements:
- **[MCUXpresso for VS Code](https://www.nxp.com/design/design-center/software/development-software/mcuxpresso-software-and-tools-/mcuxpresso-for-visual-studio-code:MCUXPRESSO-VSC)** running on [VS Code](https://code.visualstudio.com/)
- **MCUXpresso SDK v25.12.00** (can be imported from scratch using VS Code)
- **MCUXpresso Secure Provisioning Tool v25.12** to build and write a persistent bootable image to the flash for i.MX RT1186
- **[NXP FreeMASTER](https://www.nxp.com/design/design-center/software/development-software/freemaster-run-time-debugging-tool:FREEMASTER)** for motor control tuning and monitoring (optional)
- **Linux/Ubuntu** on NVIDIA DGX Spark
- **HSB (host-side) source code** – Link provided in the Host Setup instructions in the Setup section below

### Motor Control SDK Documentation:
- For motor control-specific setup, tuning, and FreeMASTER usage, refer to the [MCUXpresso SDK Motor Control User Guide](https://docs.nxp.com/bundle/UG10300/page/Common/Introduction.html)

### Additional Software:
- FreeRTOS-based implementation (CM7)
- LwIP TCP/IP stack for network connectivity (CM7)
- Hololink protocol implementation (CM7)
- PMSM FOC motor control with encoder (CM33)
- FreeMASTER communication driver (CM33)
- MCMGR multicore manager (CM33 – boots CM7)
- MU inter-core communication layer (CM33 and CM7)
- Holoscan framework application (NVIDIA side)

## 2. Hardware<a name="step2"></a>

### Requirements:
- **FRDM-IMXRT1186 development board**
- **FRDM-MC-LVPMSM** motor control shield with encoder
- **PMSM motor** – see [FreeMASTER Motor Control](#section34) for preconfigured motor options. Tested with [BLY17 Anaheim motor](https://anaheimautomation.com/brushless-dc/brushless-motors/brushless-motors/bly17/)
- **Power supply** for motor control shield
- **NVIDIA GPU with ConnectX NIC** with RoCE protocol support (this demo has been tested with NVIDIA DGX Spark)
- **PC** to connect to FRDM-IMXRT1186 for building/debugging the projects
- **USB Type-C cable** (for MCU-Link debug connection)
- **Ethernet RJ45 connector cables**
- **QSA QSFP to SFP adapter**
- **SFP to RJ45 adapter**
- **(Optional)** – Keyboard, mouse, monitor for NVIDIA GPU

### Connection Details:
- Connect the FRDM-IMXRT1186 USB debug port (J23) to a PC
- Attach the FRDM-MC-LVPMSM motor control shield to the FRDM-IMXRT1186 board
- Short jumpers J12 (1-2) and J13 (2-3) and connect ENET port J56A on FRDM-IMXRT1186 to QSFP0 on NVIDIA DGX Spark (via a QSA QSFP to SFP adapter + SFP to RJ45 adapter)
- Connect the 10GbE ETH RJ45 port on DGX Spark to the network for Internet access
- Use NVIDIA documentation https://docs.nvidia.com/dgx/dgx-spark/first-boot.html to set up DGX Spark for the first time, or look up for appropriate documentation on the NVIDIA website if you are using a different GPU with RoCE support

![Hardware Setup](images/Setup_FRDM.png)

## 3. Setup<a name="step3"></a>

### 3.1 Pre-requisites

#### Motor Control Setup:
- Follow the [MCUXpresso SDK Motor Control User Guide](https://docs.nxp.com/bundle/UG10300/page/Common/Introduction.html) for motor control hardware setup, FreeMASTER configuration, and motor tuning procedures

#### NVIDIA Platform Setup:
- Perform the steps for the initial or first time setup for NVIDIA platform. Steps for initial setup of NVIDIA DGX Spark are available in NVIDIA documentation: https://docs.nvidia.com/dgx/dgx-spark/first-boot.html
- Then follow the steps given at https://docs.nvidia.com/holoscan/sensor-bridge/latest/setup.html to set up your RoCE receiver
- Build the Holoscan Sensor Bridge demo container at https://docs.nvidia.com/holoscan/sensor-bridge/latest/build.html
- Copy the example application receiver script (`example_app_rx_mc.py`) provided as a part of this demo package on the NVIDIA platform inside `holoscan-sensor-bridge/tests` directory

#### Network Configuration:
- This project is set up for DHCP. Run a DHCP server on the host NVIDIA platform so that it assigns an IP to the FRDM-IMXRT1186 connected to it. Alternatively, the project for i.MX RT1186 can be reconfigured for a static IP
- In the `example_app_rx_mc.py` script, update the IP in `hololink_module.Enumerator.find_channel()` to match the IP that was assigned by DHCP to the FRDM-IMXRT1186 interface
- To obtain this IP, temporarily uncomment the following line of code in `example_app_rx_mc.py` when you run the demo the very first time:
  ```python
  #os.environ["HOLOSCAN_LOG_LEVEL"] = "TRACE"
  ```
- This will enable the printing of enumeration messages from the i.MX RT1186 on the host side. The IP shown as **"your_ip_address"** or **"enumeration peer_address"** in the enumeration messages is the IP that you need to provide in `hololink_module.Enumerator.find_channel()`
- Once you have obtained this IP, comment out the line again so you do not see the enumeration messages going forward

### 3.2 Building and Running the Demo

This demo consists of two projects that must both be built:

| Project | Core | Description |
|---------|------|-------------|
| `frdmimxrt1186_mc_pmsm_enc_cm33` | Cortex-M33 | PMSM motor control with encoder + multicore boot (primary boot image) |
| `frdmimxrt1186_hololink_freertos_cm7` | Cortex-M7 | Hololink HSB protocol + Ethernet streaming (secondary image) |

#### Before building (FreeMASTER users):
- In `frdmimxrt1186_mc_pmsm_enc_cm33/source/main.c`, update the `g_sAppIdFM.cUserPath1` string to the **relative path** of this project's `freemaster/` directory on your machine. This allows FreeMASTER to pull in the default motor configurations for selection. FreeMaster will deny absolute paths.

#### Step 1: Import the Projects
- Import both the CM33 Motor Control application and the CM7 HSB Bridge application to MCUXpresso for VS Code using the quickstart panel of the extension "Import Project"

![Quickstart Panel](images/import_project_quickstart.png)

![Import Project](images/import_project.png)

#### Step 2: Build the Projects
- After import, build both images. The CM33 project produces the primary boot image and the CM7 project produces the secondary image.

![Build Project](images/build_project_vscode.png)


#### Step 3: Build a Bootable Image for FRDM-RT1186 (required one time step) and boot from this demo image**(required)**
- To combine both images into a bootable container image, see the Secure Provisioning Tool flow in the following section

#### Step 4: Start the Receiver
- On the NVIDIA (DGX Spark) platform, start the receiver script from the shell prompt inside the holoscan sensor bridge demo container by running the command:

```bash
python3 tests/example_app_rx_mc.py
```
### 3.3 Secure Provisioning Tool (SPT) Flow to Build a Bootable Image

The following steps utilize the Secure Provisioning Tool User Guide. The SPT flow is required for this demo since both CM33 and CM7 images must be combined into a single boot container to run simultaneously.

**Reference:** [MCUXSPTUG_25.12: Secure Provisioning Tool User Guide 25.12 | NXP Semiconductors](https://docs.nxp.com/bundle/MCUXSPTUG_25.12/page/06_processor_specific_workflow.html#id_b3f7f0da-3198-430e-8cf8-d0ad3fda3e4a__id_3f46a286-d68f-4c0a-96d8-594bb40ae286)

#### Step 1: Create New Workspace
- Once you have built the images for both CM33 and CM7 using the above build steps, open Secure Provisioning Tool
- When prompted for a new workspace, select MIMXRT1186 (FRDM-IMXRT1186) and click Create

![SPT Step 1](images/spt1.png)

#### Step 2: Browse for CM33 Image
- Browse for the CM33 image, this will be the primary boot image
- Navigate to: `frdmimxrt1186_mc_pmsm_enc_cm33/debug/mc_pmsm_enc_cm33.elf`

![SPT Step 2](images/spt2.png)

#### Step 3: Add Additional Images
- Click the "Additional Images Button"

![SPT Step 3](images/spt3.png)

#### Step 4: Configure CM7 Image
- Enable Image 1, and click the 3 dots to navigate to the CM7 image path
- Navigate to: `frdmimxrt1186_hololink_freertos_cm7/flexspi_nor_debug/hololink_freertos_cm7.elf`

![SPT Step 4](images/spt4.png)

![SPT Step 5](images/spt5.png)

#### Step 5: Set Image Type
- Select: "Executable" under "Image Type"

![SPT Step 6](images/spt6.png)

#### Step 6: Configure Core and Addresses
- Select: "cortex-m7" under "Core ID"

![SPT Step 7](images/spt7.png)

- Configure the following addresses:

| Field | Value | Notes |
|-------|-------|-------|
| **Load address** | `0x04800000` | From linker/map file (FlexSPI1 boot alias + 8MB offset) |
| **Entry Point** | `0x04800000` | Same as load address |
| **Offset in AHAB** | `0x7FF000` | Calculated: Load addr (0x04800000) − FlexSPI1 base (0x04000000) − AHAB offset (0x1000) |
| **Boot mem. addr** | `0x14800000` | Calculated automatically (FlexSPI1 execution alias) |

> **Important:** These addresses differ from the EVK demo. The FRDM-IMXRT1186 uses FlexSPI1 (boot alias `0x04000000`, execution alias `0x14000000`) rather than the EVK's FlexSPI NOR (boot alias `0x28000000`). If you see the EVK default addresses (e.g. `0x28800000`), they must be changed to the values above.

#### Step 7: Final Configuration
- Final result:

![SPT Step 8](images/spt8.png)

#### Step 8: Build Image
- Click Okay – Then Build Image:

![SPT Step 9](images/spt9.png)

#### Step 9: Test Connection
- After build completion, set the boot mode DIP switch (J60) to SDP mode (SW1=1, SW2=0, SW3=0), and plug USB cable between host PC and USB (J63)
- Ensure the board is powered by selecting the desired power source with jumper J4:
  - J4 pins 1-2: barrel jack connector
  - J4 pins 3-4: USB J63
  - J4 pins 5-6: USB J23
- Power on the board, then test connection over USB

![SPT Step 10](images/spt10.png)

![SPT Step 11](images/spt11.png)

#### Step 10: Write Image
- Navigate to the "Write image" Tab, and click "Write image"

![SPT Step 12](images/spt12.png)

- Change the boot mode DIP switch (J60) to FlexSPI boot mode (SW1=0, SW2=0, SW3=1) and reset the board
- Now the board should boot the demo image at POR

### 3.4 FreeMASTER Motor Control<a name="section34"></a>

[FreeMASTER](https://www.nxp.com/design/design-center/software/development-software/freemaster-run-time-debugging-tool:FREEMASTER) is used to monitor and tune the motor control application running on CM33.

The `freemaster/` directory contains motor configuration files, each tuned for a different motor:

| File | Motor | Pole Pairs | Rs (Ω) | Ke (V·s/rad) | I_nom (A) | N_nom (RPM) |
|------|-------|:----------:|:------:|:------------:|:---------:|:-----------:|
| `m1_pmsm_appconfig.h` | BLY17 | 4 | 0.164 | 0.0336 | 8 | 4000 |
| `m2_pmsm_appconfig.h` | Teknic M-2311P-LN-08D | 4 | 0.54 | 0.0548 | 8 | 4000 |

Select the appropriate configuration in FreeMASTER that matches your motor.

This demo uses the **floating-point PMSM with encoder** FreeMASTER project (`pmsm_float_enc.pmpx`).

1. Open the `pmsm_float_enc.pmpx` project file from the SDK: `middleware/motor_control/freemaster/pmsm_float_enc.pmpx`
2. Connect to the board via the USB debug port (J23) which provides the LPUART1 serial interface
3. Refer to the [Motor Control User Guide](https://docs.nxp.com/bundle/UG10300/page/Common/Introduction.html) for FreeMASTER Motor Control usage

**Example FreeMASTER speed control view:**

![FreeMASTER Speed Control](images/fmaster_speed_control.png)

**Example FreeMASTER position control view:**

![FreeMASTER Position Control](images/fmaster_position_control.png)

## 4. Results<a name="step4"></a>

**Motor at rest, position = 1000 revolutions:**

![Motor at rest](images/motor_rest_1000rev.png)

**Motor free spinning at 1000 RPM, starting from 0 revolutions:**

![Motor free spinning](images/motor_free_spin_500rpm.png)

The demonstration successfully shows:
- Real-time motor position data transmission from i.MX RT1186 to NVIDIA GPU using RoCEv2 protocol
- Zero-copy, low-latency data transfer directly to GPU memory
- Motor position data transmitted via RDMA
- Real-time monitoring of received data, packet counts, and data rates on the host side
- Dual-core operation: real-time PMSM motor control on CM33 + high-speed networking on CM7

This serves as a foundation for real-time sensor-to-GPU pipelines suitable for applications such as robotics, autonomous vehicles, and industrial automation.

## 5. FAQs<a name="step5"></a>

**Q: Can I use a static IP instead of DHCP?**

A: Yes, the project for i.MX RT1186 can be reconfigured for a static IP instead of DHCP.

**Q: What if I'm using a different NVIDIA GPU instead of DGX Spark?**

A: Ensure your NVIDIA GPU has a ConnectX NIC with RoCE protocol support. Refer to the appropriate NVIDIA documentation for your specific GPU model for setup instructions.

**Q: Can I run the HSB data path without motor hardware?**

A: Yes. Set `HSB_DEMO_MODE` to `1` in `hololink_freertos.c` to send an incrementing counter instead of motor position data.

**Q: Why are the SPT addresses different from the EVK demo?**

A: The FRDM-IMXRT1186 boots from FlexSPI1 (boot alias `0x04000000`, execution alias `0x14000000`) while the EVK uses FlexSPI NOR (boot alias `0x28000000`, execution alias `0x38000000`). This means the CM7 load address is `0x04800000` for FRDM vs. `0x28800000` for EVK. See the SPT section above for full address details.

## 6. Support<a name="step6"></a>

#### Project Metadata

<!----- Boards ----->
[![Board badge](https://img.shields.io/badge/Board-FRDM&ndash;IMXRT1186-blue)]()

<!----- Categories ----->
[![Category badge](https://img.shields.io/badge/Category-MOTOR%20CONTROL-yellowgreen)](https://mcuxpresso.nxp.com/appcodehub?category=motor_control)
[![Category badge](https://img.shields.io/badge/Category-NETWORKING-yellowgreen)](https://mcuxpresso.nxp.com/appcodehub?category=networking)
[![Category badge](https://img.shields.io/badge/Category-INDUSTRIAL-yellowgreen)](https://mcuxpresso.nxp.com/appcodehub?category=industrial)

<!----- Peripherals ----->
[![Peripheral badge](https://img.shields.io/badge/Peripheral-ETHERNET-yellow)](https://mcuxpresso.nxp.com/appcodehub?peripheral=ethernet)
[![Peripheral badge](https://img.shields.io/badge/Peripheral-PWM-yellow)](https://mcuxpresso.nxp.com/appcodehub?peripheral=pwm)
[![Peripheral badge](https://img.shields.io/badge/Peripheral-ADC-yellow)](https://mcuxpresso.nxp.com/appcodehub?peripheral=adc)
[![Peripheral badge](https://img.shields.io/badge/Peripheral-ENCODER-yellow)](https://mcuxpresso.nxp.com/appcodehub?peripheral=encoder)

<!----- Toolchains ----->
[![Toolchain badge](https://img.shields.io/badge/Toolchain-GCC-orange)](https://mcuxpresso.nxp.com/appcodehub?toolchain=gcc)

Questions regarding the content/correctness of this example can be entered as Issues within this GitHub repository.

>**Warning**: For more general technical questions regarding NXP Microcontrollers and the difference in expected functionality, enter your questions on the [NXP Community Forum](https://community.nxp.com/)

[![Follow us on Youtube](https://img.shields.io/badge/Youtube-Follow%20us%20on%20Youtube-red.svg)](https://www.youtube.com/NXP_Semiconductors)
[![Follow us on LinkedIn](https://img.shields.io/badge/LinkedIn-Follow%20us%20on%20LinkedIn-blue.svg)](https://www.linkedin.com/company/nxp-semiconductors)
[![Follow us on Facebook](https://img.shields.io/badge/Facebook-Follow%20us%20on%20Facebook-blue.svg)](https://www.facebook.com/nxpsemi/)
[![Follow us on Twitter](https://img.shields.io/badge/X-Follow%20us%20on%20X-black.svg)](https://x.com/NXP)

## 7. Release Notes<a name="step7"></a>
| Version | Description / Update                           | Date                        |
|:-------:|------------------------------------------------|----------------------------:|
| 1.0     | Initial release on Application Code Hub        | March 13<sup>th</sup> 2026 |
