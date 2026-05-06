/*
 * USB descriptors for a mouse-only TinyUSB HID device
 */

#include "bsp/board_api.h"
#include "tusb.h"
#include "usb_descriptors.h"

//--------------------------------------------------------------------+
// USB IDs
//--------------------------------------------------------------------+

#define BUILD_PID(cls, bit)  ((CFG_TUD_##cls) << (bit))

#define USB_VID_VALUE  0xCafe
#define USB_BCD_VALUE  0x0200

#define USB_PID_VALUE  (0x4000 | BUILD_PID(CDC, 0) | BUILD_PID(MSC, 1) | \
                        BUILD_PID(HID, 2) | BUILD_PID(MIDI, 3) |        \
                        BUILD_PID(VENDOR, 4))

//--------------------------------------------------------------------+
// Device Descriptor
//--------------------------------------------------------------------+

static tusb_desc_device_t const device_descriptor =
{
    .bLength            = sizeof(tusb_desc_device_t),
    .bDescriptorType    = TUSB_DESC_DEVICE,

    .bcdUSB             = USB_BCD_VALUE,

    .bDeviceClass       = TUSB_CLASS_UNSPECIFIED,
    .bDeviceSubClass    = 0x00,
    .bDeviceProtocol    = 0x00,

    .bMaxPacketSize0    = CFG_TUD_ENDPOINT0_SIZE,

    .idVendor           = USB_VID_VALUE,
    .idProduct          = USB_PID_VALUE,
    .bcdDevice          = 0x0100,

    .iManufacturer      = 1,
    .iProduct           = 2,
    .iSerialNumber      = 3,

    .bNumConfigurations = 1
};

uint8_t const *tud_descriptor_device_cb(void)
{
    return (uint8_t const *)&device_descriptor;
}

//--------------------------------------------------------------------+
// HID Report Descriptor
//--------------------------------------------------------------------+

static uint8_t const mouse_report_descriptor[] =
{
    TUD_HID_REPORT_DESC_MOUSE(HID_REPORT_ID(REPORT_ID_MOUSE))
};

uint8_t const *tud_hid_descriptor_report_cb(uint8_t instance)
{
    (void) instance;
    return mouse_report_descriptor;
}

//--------------------------------------------------------------------+
// Configuration Descriptor
//--------------------------------------------------------------------+

enum
{
    USB_ITF_HID = 0,
    USB_ITF_COUNT
};

#define HID_ENDPOINT_IN       0x81
#define USB_CONFIG_TOTAL_LEN  (TUD_CONFIG_DESC_LEN + TUD_HID_DESC_LEN)

static uint8_t const configuration_descriptor[] =
{
    TUD_CONFIG_DESCRIPTOR(
        1,
        USB_ITF_COUNT,
        0,
        USB_CONFIG_TOTAL_LEN,
        TUSB_DESC_CONFIG_ATT_REMOTE_WAKEUP,
        100
    ),

    TUD_HID_DESCRIPTOR(
        USB_ITF_HID,
        0,
        HID_ITF_PROTOCOL_NONE,
        sizeof(mouse_report_descriptor),
        HID_ENDPOINT_IN,
        CFG_TUD_HID_EP_BUFSIZE,
        5
    )
};

uint8_t const *tud_descriptor_configuration_cb(uint8_t index)
{
    (void) index;
    return configuration_descriptor;
}

//--------------------------------------------------------------------+
// String Descriptors
//--------------------------------------------------------------------+

enum
{
    USB_STR_LANGID = 0,
    USB_STR_MANUFACTURER,
    USB_STR_PRODUCT,
    USB_STR_SERIAL
};

static char const *const usb_strings[] =
{
    (char const[]){ 0x09, 0x04 },
    "TinyUSB",
    "Pico Mouse",
    NULL
};

static uint16_t string_descriptor_buffer[33];

static size_t copy_ascii_string(uint16_t *dst, char const *src, size_t max_len)
{
    size_t len = strlen(src);

    if (len > max_len) {
        len = max_len;
    }

    for (size_t i = 0; i < len; i++) {
        dst[i] = (uint8_t)src[i];
    }

    return len;
}

uint16_t const *tud_descriptor_string_cb(uint8_t index, uint16_t langid)
{
    (void) langid;

    size_t char_count = 0;
    size_t const max_chars = 32;

    if (index == USB_STR_LANGID) {
        memcpy(&string_descriptor_buffer[1], usb_strings[USB_STR_LANGID], 2);
        char_count = 1;
    }
    else if (index == USB_STR_SERIAL) {
        char_count = board_usb_get_serial(&string_descriptor_buffer[1], max_chars);
    }
    else {
        uint8_t string_count = sizeof(usb_strings) / sizeof(usb_strings[0]);

        if (index >= string_count || usb_strings[index] == NULL) {
            return NULL;
        }

        char_count = copy_ascii_string(
            &string_descriptor_buffer[1],
            usb_strings[index],
            max_chars
        );
    }

    string_descriptor_buffer[0] =
        (uint16_t)((TUSB_DESC_STRING << 8) | (2 * char_count + 2));

    return string_descriptor_buffer;
}