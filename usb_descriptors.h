#ifndef USB_DESCRIPTORS_H
#define USB_DESCRIPTORS_H

/*
 * HID report IDs
 * Mouse-only device: only one active report ID is needed.
 */

typedef enum
{
    REPORT_ID_MOUSE = 1,
    REPORT_ID_COUNT
} hid_report_id_t;

#endif  // USB_DESCRIPTORS_H