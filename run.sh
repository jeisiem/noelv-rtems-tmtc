#!/bin/bash

gnome-terminal -- picsimlab
sleep 1
spike --isa=RV32IM  --real-time-clint -m0x40000000:0x01000000,0xFFFF0000:0x10000 ./Debug/icusw
