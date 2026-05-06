#ifndef MPU6050_DRIVER_H
#define MPU6050_DRIVER_H

#include <stdbool.h>
#include <stdint.h>

/* MPU6050 I2C addresses */
#define MPU6050_ADDR_PRIMARY   0x68
#define MPU6050_ADDR_SECONDARY 0x69

/* Keep old names compatible with existing .c file */
#define MPU6050_ADDR           MPU6050_ADDR_PRIMARY
#define MPU6050_ALT_ADDR       MPU6050_ADDR_SECONDARY

/* MPU6050 register map */
enum
{
    MPU6050_REG_CONFIG       = 0x1A,
    MPU6050_REG_GYRO_CONFIG  = 0x1B,
    MPU6050_REG_ACCEL_CONFIG = 0x1C,
    MPU6050_REG_ACCEL_XOUT_H = 0x3B,
    MPU6050_REG_PWR_MGMT_1   = 0x6B,
    MPU6050_REG_PWR_MGMT_2   = 0x6C,
    MPU6050_REG_WHO_AM_I     = 0x75
};

/* Keep old register macro names compatible */
#define CONFIG        MPU6050_REG_CONFIG
#define GYRO_CONFIG   MPU6050_REG_GYRO_CONFIG
#define ACCEL_CONFIG  MPU6050_REG_ACCEL_CONFIG
#define ACCEL_XOUT_H  MPU6050_REG_ACCEL_XOUT_H
#define PWR_MGMT_1    MPU6050_REG_PWR_MGMT_1
#define PWR_MGMT_2    MPU6050_REG_PWR_MGMT_2
#define WHO_AM_I      MPU6050_REG_WHO_AM_I

typedef struct
{
    int16_t ax_raw;
    int16_t ay_raw;
    int16_t az_raw;

    int16_t temp_raw;

    int16_t gx_raw;
    int16_t gy_raw;
    int16_t gz_raw;

    float ax_g;
    float ay_g;
    float az_g;

    float temp_c;

    float gx_dps;
    float gy_dps;
    float gz_dps;

} mpu6050_data_t;

extern uint8_t g_imu_addr;

bool mpu6050_setup(void);
void mpu6050_read_all(uint8_t addr, mpu6050_data_t *data);

#endif  /* MPU6050_DRIVER_H */