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

# Modified by NXP 2026

# This is an example application that uses the Holoscan framework to receive motor control position data from a Hololink/HSB
# device such as the i.MX RT1180 over RoCE (RDMA over Converged Ethernet) and prints the motor position data, number of revolutions and 
# instantaneous RPM every 100th host count.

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
        print("\n" + "="*75)
        print(f"{'Host Count':<15} {'Encoder count':<20} {'Revolutions':<20} {'RPM':<15}")
        print("="*75)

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
                mcu_count = int.from_bytes(cp_frame[:4].tobytes(),
                           byteorder='little',
                           signed=True)

                # Calculate number of revolutions
                revolutions = mcu_count / 32768.0
                
                # Calculate instantaneous RPM
                if self._last_mcu_count > 0:
                    interval = current_time - self._last_time
                    position_change = mcu_count - self._last_mcu_count
                    revolutions_per_second = (position_change / 32768.0) / interval
                    instant_rpm = revolutions_per_second * 60.0
                else:
                    instant_rpm = 0.0
                
                # Print row
                print(f"{self._count:<15} {mcu_count:<20} {revolutions:<20.4f} {instant_rpm:<15.2f}")
                
                # Update last values
                self._last_count = self._count
                self._last_mcu_count = mcu_count
                self._last_time = current_time
                
                if self._count % 1000 == 0:
                    print("-"*75)

    def stop(self):
        if self._start_time:
            total_time = time.time() - self._start_time
            print("="*75)
            print(f"Session ended - Total: {self._count} packets in {total_time:.2f}s (Avg: {self._count/total_time:.2f} pkt/s)")
            print("="*75)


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
    channel_metadata = hololink_module.Enumerator.find_channel("192.168.0.152")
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
