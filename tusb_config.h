#ifndef TUSB_CONFIG_H
#define TUSB_CONFIG_H

#ifdef __cplusplus
extern "C" {
#endif

/*
 * TinyUSB configuration for Raspberry Pi Pico
 * Device mode only, HID mouse only.
 */

/* Root hub port */
#ifndef BOARD_TUD_RHPORT
  #define BOARD_TUD_RHPORT  0
#endif

/* USB speed */
#ifndef BOARD_TUD_MAX_SPEED
  #define BOARD_TUD_MAX_SPEED  OPT_MODE_FULL_SPEED
#endif

/*
 * Do not define CFG_TUSB_OS in this file.
 * The Pico SDK provides it through CMake as:
 * -DCFG_TUSB_OS=OPT_OS_PICO
 */

/* General TinyUSB options */
#define CFG_TUSB_DEBUG        0
#define CFG_TUD_ENABLED       1
#define CFG_TUH_ENABLED       0

/* Device controller mode */
#define CFG_TUSB_RHPORT0_MODE (OPT_MODE_DEVICE | BOARD_TUD_MAX_SPEED)

/* Control endpoint size */
#define CFG_TUD_ENDPOINT0_SIZE 64

/* Enabled USB device classes */
#define CFG_TUD_HID           1
#define CFG_TUD_CDC           0
#define CFG_TUD_MSC           0
#define CFG_TUD_MIDI          0
#define CFG_TUD_VENDOR        0

/* HID endpoint buffer size */
#define CFG_TUD_HID_EP_BUFSIZE 16

#ifdef __cplusplus
}
#endif

#endif  /* TUSB_CONFIG_H */