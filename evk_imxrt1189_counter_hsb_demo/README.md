# NXP Application Code Hub
[<img src="https://mcuxpresso.nxp.com/static/icon/nxp-logo-color.svg" width="100"/>](https://www.nxp.com)

## HSB Counter Demo for MIMXRT1180-EVK



![Current Setup](images/current_setup.png)

This demo runs Hololink/HSB application on the Cortex-M7 core with a complementary multicore trigger application on the Cortex-M33. In this configuration, the i.MX RT1180 transmits data packets from an incrementing counter (simulating sensor or motor control data) directly to GPU memory over Ethernet using RDMA (Remote Direct Memory Access), enabling zero-copy, low-latency data transfer. This demonstration establishes a foundation for real-time sensor-to-GPU pipelines applicable to robotics, autonomous vehicles, and industrial automation. Developers can utilize this example as a baseline framework to build custom applications that integrate with HSB to illustrate how embedded systems can leverage GPU compute capabilities with minimal latency overhead. This demo example is provided for MIMXRT1180-EVK which is equipped with connectivity for a highly integrated TSN (Time-Sensitive Networking) Ethernet switch.


#### Boards: MIMXRT1180-EVK
#### Categories: Motor Control, Networking, Industrial
#### Peripherals: ETHERNET
#### Toolchains: IAR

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
- **[IAR Embedded Workbench](https://www.iar.com/embedded-development-tools/iar-embedded-workbench)** (tested with version 9.60.4) for debugging/compiling the project
- **[MCUXpresso Secure Provisioning Tool v25.12](https://www.nxp.com/design/design-center/software/development-software/mcuxpresso-software-and-tools-/mcuxpresso-secure-provisioning-tool:MCUXPRESSO-SECURE-PROVISIONING)** to build and write a persistent bootable image to the flash for i.MX RT1180
- **Linux/Ubuntu** on NVIDIA DGX Spark
- **HSB (host-side) source code** – Link provided in the Host Setup instructions in the Setup section below

### Additional Software:
- FreeRTOS-based implementation
- LwIP TCP/IP stack for network connectivity
- Hololink protocol implementation
- Holoscan framework application (NVIDIA side)

## 2. Hardware<a name="step2"></a>

### Requirements:
- **[i.MX RT1180 Evaluation kit (MIMXRT1180-EVK)](https://www.nxp.com/design/design-center/development-boards-and-designs/MIMXRT1180-EVK)**
- **NVIDIA GPU with ConnectX NIC** with RoCE protocol support (this demo has been tested with [NVIDIA DGX Spark](https://www.nvidia.com/en-us/products/workstations/dgx-spark/))
- **PC** to connect to i.MX RT1180 for debugging/running the demo
- **USB Type A to micro-B cable**
- **Ethernet RJ45 connector cables**
- **QSA QSFP to SFP adapter**
- **SFP to RJ45 adapter**
- **(Optional)** – Keyboard, mouse, monitor for NVIDIA GPU

### Connection Details:
- Connect MCU-link (J53) on the EVK to a PC
- Connect ENET4 (J32) on EVK to QSFP0 on NVIDIA DGX Spark (via a QSA QSFP to SFP adapter + SFP to RJ45 adapter)
- Connect the 10GbE ETH RJ45 port on DGX Spark to the network for Internet access
- Use NVIDIA documentation https://docs.nvidia.com/dgx/dgx-spark/first-boot.html to set up DGX Spark for the first time, or look up for appropriate documentation on the NVIDIA website if you are using a different GPU with RoCE support

![Hardware Setup](images/hardware_setup.png)

## 3. Setup<a name="step3"></a>

### 3.1 Pre-requisites

#### NVIDIA Platform Setup:
- Perform the steps for the initial or first time setup for NVIDIA platform. Steps for initial setup of NVIDIA DGX Spark are available in NVIDIA documentation: https://docs.nvidia.com/dgx/dgx-spark/first-boot.html
- Then follow the steps given at https://docs.nvidia.com/holoscan/sensor-bridge/latest/setup.html to set up your RoCE receiver
- Build the Holoscan Sensor Bridge demo container at https://docs.nvidia.com/holoscan/sensor-bridge/latest/build.html
- Copy the example application receiver script (`example_app_rx.py`) provided as a part of this demo package on the NVIDIA platform inside `holoscan-sensor-bridge/tests` directory

#### Network Configuration:
- This project is set up for DHCP. Run a DHCP server on the host NVIDIA platform so that it assigns an IP to the i.MX RT1180 connected to it. Alternatively, the project for i.MX RT1180 can be reconfigured for a static IP
- In the `example_app_rx.py` script, update the IP in `hololink_module.Enumerator.find_channel()` to match the IP that was assigned by DHCP to the i.MX RT1180 EVK interface
- To obtain this IP, temporarily uncomment the following line of code in `example_app_rx.py` when you run the demo the very first time:
  ```python
  #os.environ["HOLOSCAN_LOG_LEVEL"] = "TRACE"
  ```
- This will enable the printing of enumeration messages from the i.MX RT1180 on the host side. The IP shown as "your_ip_address" or "enumeration peer_address" in the enumeration messages is the IP that you need to provide in `hololink_module.Enumerator.find_channel()`
- Once you have obtained this IP, comment out the line again so you do not see the enumeration messages going forward

### 3.2 Building and Running the Demo

#### Step 1: Open the Project
- Download/unzip the demo package on the PC (same PC which is connected to i.MX RT1180 EVK MCU link and on which you have IAR and Secure Provisioning Tool)
- Open the `cm7/iar/hololink_freertos_cm7` IAR IDE Workspace file. This will open the project in IAR

![Open Project in IAR](images/open_project_in_iar.png)

#### Step 2: Clean the Project
- Right click on the project name and clean the project

![Clean Project](images/clean_project.png)

#### Step 3: Build the Project
- Build the project using the green button on top of the IAR window

![Build Project](images/build_project.png)

#### Step 4: Start the Receiver
- On the NVIDIA (DGX Spark) platform, start the receiver script from the shell prompt inside the holoscan sensor bridge demo container by running the command:

```bash
python3 tests/example_app_rx.py
```

#### Step 5: Run the Demo
- Then immediately start running the demo from IAR

![Run Project](images/run_project.png)

- To build a persistent bootable image to start running the demo on POR, see the Secure Provisioning Tool flow in the following section

### 3.3 Secure Provisioning Tool (SPT) Flow to Build a Bootable Image

The following steps utilize the Secure Provisioning Tool User Guide. These steps are optional and need to be performed if you want to boot from a persistent image at POR.

**Reference:** [MCUXSPTUG_25.12: Secure Provisioning Tool User Guide 25.12 | NXP Semiconductors](https://docs.nxp.com/bundle/MCUXSPTUG_25.12/page/04_installation.html#)

#### Step 1: Create New Workspace
- Once you have built the image for cm7 using the above build steps, open Secure Provisioning Tool
- When prompted for a new workspace, select MIMXRT1189 (RT1180-EVK)

![SPT Step 1](images/spt1.png)

#### Step 2: Browse for CM33 Image
- Browse for the CM33 image, this will be the primary boot image. This image is provided as a part of this demo release and is named `multicore_trigger_cm33.elf`

![SPT Step 2](images/spt2.png)

#### Step 3: Add Additional Images
- Click the "Additional Images Button"

![SPT Step 3](images/spt3.png)

#### Step 4: Configure CM7 Image
- Enable Image 1, and click the 3 dots to navigate to the CM7 image path

![SPT Step 4](images/spt4.png)

![SPT Step 5](images/spt5.png)

#### Step 5: Set Image Type
- Select: "Executable" under "Image Type"

![SPT Step 6](images/spt6.png)

#### Step 6: Configure Core and Addresses
- Select: "cortex-m7" under "Core ID"

![SPT Step 7](images/spt7.png)

- **Load address** (0x28800000) - Derived from the linker/map file
- **Entry Point** (0x28800000) - Same as load address in this application
- **Offset in AHAB** (0x7FF000) - It is calculated as: Load address (0x28800000) - FlexSPI NOR base address (0x28000000) - AHAB image offset in FlexSPI NOR (0x1000)
- **Boot mem. addr** – Calculated Automatically

#### Step 7: Final Configuration
- Final result:

![SPT Step 8](images/spt8.png)

#### Step 8: Build Image
- Click Okay – Then Build Image:

![SPT Step 9](images/spt9.png)

#### Step 9: Test Connection
- After build completion, ensure the EVK board has SW5 set to 0-0-0-1 (SDP mode), and plug USB cable between host PC and USB_OTG1
- Power on the board, then test connection over USB

![SPT Step 10](images/spt10.png)

![SPT Step 11](images/spt11.png)

#### Step 10: Write Image
- Navigate to the "Write image" Tab, and click "Write image"

![SPT Step 12](images/spt12.png)

- Change the DIP switch SW5 settings to 0-1-0-0 and reset the board
- Now the board should boot the demo image at POR

## 4. Results<a name="step4"></a>

Once the demo starts running, you should see the data packets being received on NVIDIA DGX Spark, and the packet counts and data rates being printed every 100 packets on the host.

![Results](images/results.png)

The demonstration successfully shows:
- Real-time data transmission from i.MX RT1180 to NVIDIA GPU using RoCEv2 protocol
- Zero-copy, low-latency data transfer directly to GPU memory
- Incremental counter data (32-bit) transmitted via RDMA
- Real-time monitoring of received data, packet counts, and data rates on the host side

This serves as a foundation for real-time sensor-to-GPU pipelines suitable for applications such as robotics, autonomous vehicles, and industrial automation.

## 5. FAQs<a name="step5"></a>

**Q: Can I use a static IP instead of DHCP?**

A: Yes, the project for i.MX RT1180 can be reconfigured for a static IP instead of DHCP.

**Q: What if I'm using a different NVIDIA GPU instead of DGX Spark?**

A: Ensure your NVIDIA GPU has a ConnectX NIC with RoCE protocol support. Refer to the appropriate NVIDIA documentation for your specific GPU model for setup instructions.

**Q: Is the Secure Provisioning Tool flow mandatory?**

A: No, the SPT flow is optional. It's only needed if you want to boot from a persistent image at Power-On-Reset (POR). For development and testing, you can run the demo directly from IAR.



## 6. Support<a name="step6"></a>

#### Project Metadata

<!----- Boards ----->
[![Board badge](https://img.shields.io/badge/Board-MIMXRT1180&ndash;EVK-blue)](https://mcuxpresso.nxp.com/appcodehub?deviceFamily=imxrt)

<!----- Categories ----->
[![Category badge](https://img.shields.io/badge/Category-MOTOR%20CONTROL-yellowgreen)](https://mcuxpresso.nxp.com/appcodehub?category=motor_control)
[![Category badge](https://img.shields.io/badge/Category-NETWORKING-yellowgreen)](https://mcuxpresso.nxp.com/appcodehub?category=networking)
[![Category badge](https://img.shields.io/badge/Category-INDUSTRIAL-yellowgreen)](https://mcuxpresso.nxp.com/appcodehub?category=industrial)

<!----- Peripherals ----->
[![Peripheral badge](https://img.shields.io/badge/Peripheral-ETHERNET-yellow)](https://mcuxpresso.nxp.com/appcodehub?peripheral=ethernet)

<!----- Toolchains ----->
[![Toolchain badge](https://img.shields.io/badge/Toolchain-IAR-orange)](https://mcuxpresso.nxp.com/appcodehub?toolchain=iar)

Questions regarding the content/correctness of this example can be entered as Issues within this GitHub repository.

>**Warning**: For more general technical questions regarding NXP Microcontrollers and the difference in expected functionality, enter your questions on the [NXP Community Forum](https://community.nxp.com/)

[![Follow us on Youtube](https://img.shields.io/badge/Youtube-Follow%20us%20on%20Youtube-red.svg)](https://www.youtube.com/NXP_Semiconductors)
[![Follow us on LinkedIn](https://img.shields.io/badge/LinkedIn-Follow%20us%20on%20LinkedIn-blue.svg)](https://www.linkedin.com/company/nxp-semiconductors)
[![Follow us on Facebook](https://img.shields.io/badge/Facebook-Follow%20us%20on%20Facebook-blue.svg)](https://www.facebook.com/nxpsemi/)
[![Follow us on Twitter](https://img.shields.io/badge/X-Follow%20us%20on%20X-black.svg)](https://x.com/NXP)

## 7. Release Notes<a name="step7"></a>
| Version | Description / Update                           | Date                        |
|:-------:|------------------------------------------------|----------------------------:|
| 1.0     | Initial release on Application Code Hub        | March 13<sup>th</sup> 2025 |