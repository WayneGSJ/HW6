#include <stdbool.h>
#include <stdint.h>
#include <math.h>

#include "bsp/board_api.h"
#include "tusb.h"

#include "pico/stdlib.h"
#include "hardware/gpio.h"
#include "hardware/i2c.h"

#include "mpu6050.h"
#include "usb_descriptors.h"

#define I2C_BUS     i2c0
#define SDA_GPIO    0
#define SCL_GPIO    1
#define I2C_SPEED   400000

#define BTN_GPIO    14
#define REMOTE_LED  16

typedef enum {
    TILT_MOUSE = 0,
    AUTO_MOUSE = 1
} run_mode_t;

static run_mode_t mode = TILT_MOUSE;
static mpu6050_data_t accel;

static uint32_t usb_blink_ms = 250;

void tud_mount_cb(void) {
    usb_blink_ms = 1000;
}

void tud_umount_cb(void) {
    usb_blink_ms = 250;
}

void tud_suspend_cb(bool remote_wakeup_en) {
    (void) remote_wakeup_en;
    usb_blink_ms = 2500;
}

void tud_resume_cb(void) {
    usb_blink_ms = tud_mounted() ? 1000 : 250;
}

void tud_hid_report_complete_cb(uint8_t instance, uint8_t const *report, uint16_t len) {
    (void) instance;
    (void) report;
    (void) len;
}

uint16_t tud_hid_get_report_cb(uint8_t instance,
                               uint8_t report_id,
                               hid_report_type_t report_type,
                               uint8_t *buffer,
                               uint16_t reqlen) {
    (void) instance;
    (void) report_id;
    (void) report_type;
    (void) buffer;
    (void) reqlen;
    return 0;
}

void tud_hid_set_report_cb(uint8_t instance,
                           uint8_t report_id,
                           hid_report_type_t report_type,
                           uint8_t const *buffer,
                           uint16_t bufsize) {
    (void) instance;
    (void) report_id;
    (void) report_type;
    (void) buffer;
    (void) bufsize;
}

static void setup_gpio(void) {
    gpio_init(REMOTE_LED);
    gpio_set_dir(REMOTE_LED, GPIO_OUT);
    gpio_put(REMOTE_LED, 0);

    gpio_init(BTN_GPIO);
    gpio_set_dir(BTN_GPIO, GPIO_IN);
    gpio_pull_up(BTN_GPIO);
}

static void setup_i2c_bus(void) {
    i2c_init(I2C_BUS, I2C_SPEED);

    gpio_set_function(SDA_GPIO, GPIO_FUNC_I2C);
    gpio_set_function(SCL_GPIO, GPIO_FUNC_I2C);

    gpio_pull_up(SDA_GPIO);
    gpio_pull_up(SCL_GPIO);

    sleep_ms(50);
}

static int8_t accel_step(float value_g) {
    float a = fabsf(value_g);
    int8_t direction = value_g < 0.0f ? -1 : 1;

    if (a < 0.08f) {
        return 0;
    } else if (a < 0.25f) {
        return direction * 2;
    } else if (a < 0.50f) {
        return direction * 5;
    } else if (a < 0.75f) {
        return direction * 8;
    } else {
        return direction * 12;
    }
}

static void blink_usb_status(void) {
    static uint32_t last_toggle = 0;
    static bool led_on = false;

    uint32_t now = board_millis();

    if (now - last_toggle >= usb_blink_ms) {
        last_toggle = now;
        led_on = !led_on;
        board_led_write(led_on);
    }
}

static void check_mode_button(void) {
    static bool previous = true;
    static uint32_t last_change_ms = 0;

    bool current = gpio_get(BTN_GPIO);
    uint32_t now = board_millis();

    if (previous && !current && now - last_change_ms > 200) {
        last_change_ms = now;

        mode = mode == TILT_MOUSE ? AUTO_MOUSE : TILT_MOUSE;
        gpio_put(REMOTE_LED, mode == AUTO_MOUSE);
    }

    previous = current;
}

static void auto_circle_motion(int8_t *dx, int8_t *dy) {
    static uint8_t index = 0;
    static uint32_t last_step_ms = 0;

    static const int8_t x_table[16] = {
        2, 2, 1, 0, -1, -2, -2, -2,
       -2, -2, -1, 0,  1,  2,  2,  2
    };

    static const int8_t y_table[16] = {
        0, 1, 2, 2, 2, 1, 0, -1,
       -2, -2, -2, -2, -2, -1, 0, 1
    };

    uint32_t now = board_millis();

    if (now - last_step_ms >= 100) {
        last_step_ms = now;
        *dx = x_table[index];
        *dy = y_table[index];
        index = (index + 1) % 16;
    } else {
        *dx = 0;
        *dy = 0;
    }
}

static void tilt_motion(int8_t *dx, int8_t *dy) {
    mpu6050_read_all(g_imu_addr, &accel);

    *dx = accel_step(accel.ax_g);
    *dy = -accel_step(accel.ay_g);
}

static void send_mouse_update(void) {
    static uint32_t last_report_ms = 0;
    uint32_t now = board_millis();

    if (now - last_report_ms < 10) {
        return;
    }

    last_report_ms = now;

    if (!tud_hid_ready()) {
        return;
    }

    int8_t move_x = 0;
    int8_t move_y = 0;

    if (mode == TILT_MOUSE) {
        tilt_motion(&move_x, &move_y);
    } else {
        auto_circle_motion(&move_x, &move_y);
    }

    tud_hid_mouse_report(REPORT_ID_MOUSE, 0x00, move_x, move_y, 0, 0);
}

int main(void) {
    board_init();

    setup_gpio();
    setup_i2c_bus();

    if (!mpu6050_setup()) {
        while (true) {
            gpio_put(REMOTE_LED, 1);
            sleep_ms(100);
            gpio_put(REMOTE_LED, 0);
            sleep_ms(100);
        }
    }

    tusb_init();

    while (true) {
        tud_task();

        blink_usb_status();
        check_mode_button();
        send_mouse_update();
    }

    return 0;
}