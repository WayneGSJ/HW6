#include "mpu6050.h"
#include "pico/stdlib.h"
#include "hardware/i2c.h"

#define MPU_I2C i2c0
#define MPU_NOT_FOUND 0xFF

uint8_t g_imu_addr = MPU6050_ADDR;

static bool mpu_write_byte(uint8_t dev_addr, uint8_t reg_addr, uint8_t data)
{
    uint8_t packet[] = { reg_addr, data };
    return i2c_write_blocking(MPU_I2C, dev_addr, packet, sizeof(packet), false) == sizeof(packet);
}

static bool mpu_read_bytes(uint8_t dev_addr, uint8_t reg_addr, uint8_t *data, size_t count)
{
    int ret;

    ret = i2c_write_blocking(MPU_I2C, dev_addr, &reg_addr, 1, true);
    if (ret != 1) {
        return false;
    }

    ret = i2c_read_blocking(MPU_I2C, dev_addr, data, count, false);
    return ret == (int)count;
}

static uint8_t mpu_read_byte(uint8_t dev_addr, uint8_t reg_addr)
{
    uint8_t data = 0;
    mpu_read_bytes(dev_addr, reg_addr, &data, 1);
    return data;
}

static int16_t make_int16(uint8_t msb, uint8_t lsb)
{
    return (int16_t)((msb << 8) | lsb);
}

static bool valid_whoami(uint8_t value)
{
    return value == 0x68 || value == 0x98;
}

static uint8_t find_mpu6050(void)
{
    const uint8_t possible_addr[] = {
        MPU6050_ADDR,
        MPU6050_ALT_ADDR
    };

    for (int i = 0; i < 2; i++) {
        uint8_t addr = possible_addr[i];
        uint8_t id = mpu_read_byte(addr, WHO_AM_I);

        if (valid_whoami(id)) {
            return addr;
        }
    }

    return MPU_NOT_FOUND;
}

static void config_mpu6050(uint8_t addr)
{
    mpu_write_byte(addr, PWR_MGMT_1, 0x00);     // wake up
    mpu_write_byte(addr, ACCEL_CONFIG, 0x00);   // ±2g
    mpu_write_byte(addr, GYRO_CONFIG, 0x18);    // ±2000 dps
}

bool mpu6050_setup(void)
{
    uint8_t addr = find_mpu6050();

    if (addr == MPU_NOT_FOUND) {
        return false;
    }

    g_imu_addr = addr;
    config_mpu6050(g_imu_addr);

    return true;
}

void mpu6050_read_all(uint8_t addr, mpu6050_data_t *d)
{
    uint8_t raw[14] = {0};

    mpu_read_bytes(addr, ACCEL_XOUT_H, raw, sizeof(raw));

    int16_t values[7];

    for (int i = 0; i < 7; i++) {
        values[i] = make_int16(raw[i * 2], raw[i * 2 + 1]);
    }

    d->ax_raw   = values[0];
    d->ay_raw   = values[1];
    d->az_raw   = values[2];
    d->temp_raw = values[3];
    d->gx_raw   = values[4];
    d->gy_raw   = values[5];
    d->gz_raw   = values[6];

    const float accel_scale = 16384.0f;
    const float gyro_scale  = 16.384f;

    d->ax_g = d->ax_raw / accel_scale;
    d->ay_g = d->ay_raw / accel_scale;
    d->az_g = d->az_raw / accel_scale;

    d->temp_c = d->temp_raw / 340.0f + 36.53f;

    d->gx_dps = d->gx_raw / gyro_scale;
    d->gy_dps = d->gy_raw / gyro_scale;
    d->gz_dps = d->gz_raw / gyro_scale;
}