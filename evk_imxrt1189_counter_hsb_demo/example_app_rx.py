# SPDX-FileCopyrightText: Copyright (c) 2023-2024 NVIDIA CORPORATION & AFFILIATES. All rights reserved.
# SPDX-License-Identifier: Apache-2.0
#
# Licensed under the Apache License, Version 2.0 (the "License");
# you may not use this file except in compliance with the License.
# You may obtain a copy of the License at
#
# http://www.apache.org/licenses/LICENSE-2.0
#
# Unless required by applicable law or agreed to in writing, software
# distributed under the License is distributed on an "AS IS" BASIS,
# WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
# See the License for the specific language governing permissions and
# limitations under the License.

# See README.md for detailed information.

# Modified by NXP 2026

# This is an example application that uses the Holoscan framework to receive data packets from a Hololink/ Holoscan Sensor bridge 
# device such as the i.MX RT1180 over RoCE (RDMA over Converged Ethernet) and prints the packet count and data rate every 100 packets.

import argparse
import ctypes
import logging
import os
import time

import holoscan
import numpy as np
import cupy as cp
from holoscan.core import OperatorSpec, InputContext, OutputContext, ExecutionContext
import cuda.bindings.driver as cuda
from cupy import from_dlpack

import hololink as hololink_module

class Mcu():
    def __init__(self):
        pass

    def start(self):
        pass

    def stop(self):
        pass

class McuProcessorOperator(holoscan.core.Operator):
    def __init__(self, fragment, *args, **kwargs):
        super().__init__(fragment, *args, **kwargs)
        self._count = 0
        self._start_time = None
        self._last_count = 0
        self._last_mcu_count = 0
        self._last_time = None

    def setup(self, spec: OperatorSpec):
        print("setup")
        spec.input("input")

    def start(self):
        print("start")
        self._start_time = None
        print("\n" + "="*155)
        print(f"{'Host Count':<12} {'MCU Counter Data':<18} {'Received Data (hex)':<25} {'Instantaneous MCU Rate':<25} {'Instantaneous Host Rate':<26} {'Cumulative MCU Rate':<22} {'Cumulative Host Rate':<22}")
        print("="*155)

    def compute(self, op_input: InputContext, op_output: OutputContext, context: ExecutionContext):
        msg = op_input.receive("input")
        if msg:
            if self._start_time is None:
                self._start_time = time.time()
                self._last_time = self._start_time
                
            self._count += 1

            dl = msg.get("")
            np_frame = np.from_dlpack(dl)
            cp_frame = cp.asarray(np_frame)
            
            if self._count % 100 == 0:
                current_time = time.time()
                
                # Extract 32-bit counter (little-endian)
                mcu_count = int(cp_frame[0]) | (int(cp_frame[1]) << 8) | \
                           (int(cp_frame[2]) << 16) | (int(cp_frame[3]) << 24)
                
                # Calculate cumulative rates
                elapsed_time = current_time - self._start_time
                cumul_mcu_rate = mcu_count / elapsed_time
                cumul_host_rate = self._count / elapsed_time
                
                # Calculate instantaneous rates
                if self._last_mcu_count > 0:
                    interval = current_time - self._last_time
                    instant_mcu_rate = (mcu_count - self._last_mcu_count) / interval
                    instant_host_rate = (self._count - self._last_count) / interval
                else:
                    instant_mcu_rate = cumul_mcu_rate
                    instant_host_rate = cumul_host_rate
                
                # Format received data (first 8 bytes in hex)
                data_hex = ' '.join([f'{int(b):02X}' for b in cp_frame[:8]])
                
                # Print row
                print(f"{self._count:<12} {mcu_count:<18} [{data_hex}]  "
                      f"{instant_mcu_rate:>18.2f} pkt/s {instant_host_rate:>18.2f} pkt/s "
                      f"{cumul_mcu_rate:>16.2f} pkt/s {cumul_host_rate:>16.2f} pkt/s")
                
                # Update last values
                self._last_count = self._count
                self._last_mcu_count = mcu_count
                self._last_time = current_time
                
                if self._count % 1000 == 0:
                    print("-"*155)

    def stop(self):
        if self._start_time:
            total_time = time.time() - self._start_time
            print("="*155)
            print(f"Session ended - Total: {self._count} packets in {total_time:.2f}s (Avg: {self._count/total_time:.2f} pkt/s)")
            print("="*155)


class HoloscanApplication(holoscan.core.Application):
    def __init__(
        self,
        cuda_context,
        cuda_device_ordinal,
        hololink_channel,
    ):
        logging.info("__init__")
        super().__init__()
        self._cuda_context = cuda_context
        self._cuda_device_ordinal = cuda_device_ordinal
        self._hololink_channel = hololink_channel
        self._mcu = Mcu()

    def compose(self):
        logging.info("compose")


        frame_size = 1024
        frame_context = self._cuda_context

        # uncomment for RoCE Receiver -- Use if you have a ConnectX NIC
        receiver_operator = hololink_module.operators.RoceReceiverOp(
            self,
            name="receiver",
            frame_size=frame_size,
            frame_context=frame_context,
            hololink_channel=self._hololink_channel,
            device=self._mcu,
            ibv_name="rocep1s0f0",
            ibv_port=1,
        )

        # uncomment for LinuxReceiver - use if you don't have accelerated ethernet
        #receiver_operator = hololink_module.operators.LinuxReceiverOp(
        #     self,
        #     name="receiver",
        #     frame_size=frame_size,
        #     frame_context=frame_context,
        #     hololink_channel=self._hololink_channel,
        #     device=self._mcu,
        #)
        
        mcu_processor_operator = McuProcessorOperator(
            self,
            name="mcu_processor",
        )

        self.add_flow(receiver_operator, mcu_processor_operator, {("output", "input")})
        # self.add_operator(receiver_operator)



def main():
    # Uncomment for some verbosity
    #os.environ["HOLOSCAN_LOG_LEVEL"] = "TRACE"
    hololink_module.logging_level(10)
    logging.info("Initializing.")
    # Get a handle to the GPU
    (cu_result,) = cuda.cuInit(0)
    assert cu_result == cuda.CUresult.CUDA_SUCCESS
    cu_device_ordinal = 0
    cu_result, cu_device = cuda.cuDeviceGet(cu_device_ordinal)
    assert cu_result == cuda.CUresult.CUDA_SUCCESS
    cu_result, cu_context = cuda.cuDevicePrimaryCtxRetain(cu_device)
    assert cu_result == cuda.CUresult.CUDA_SUCCESS

    # Get a handle to the Hololink device
    # Replace with IP of the board
    channel_metadata = hololink_module.Enumerator.find_channel("192.168.0.150")
    hololink_channel = hololink_module.DataChannel(channel_metadata)


    # Set up the application
    application = HoloscanApplication(
        cu_context,
        cu_device_ordinal,
        hololink_channel,
    )

    # Run it.
    hololink = hololink_channel.hololink()
    hololink.start()
    hololink.reset()
    application.run()
    hololink.stop()

    (cu_result,) = cuda.cuDevicePrimaryCtxRelease(cu_device)
    assert cu_result == cuda.CUresult.CUDA_SUCCESS


if __name__ == "__main__":
    main()
