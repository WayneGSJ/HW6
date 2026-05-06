# HW6 — USB Mouse with MPU6050

This project modifies the TinyUSB `dev_hid_composite` example to create a **mouse-only USB HID device** using a Raspberry Pi Pico and an MPU6050 IMU.

The Pico reads motion data from the MPU6050 over I2C and uses it to control the computer mouse cursor. The project also includes a second mode where the mouse automatically moves in a slow circle.

## Required TinyUSB Descriptor Change

In `usb_descriptors.h`, set the mouse report ID to:

```c
REPORT_ID_MOUSE = 1