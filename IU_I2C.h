#ifndef IU_I2C_H_
#define IU_I2C_H_

#include "esp_err.h"
#include "driver/spi_master.h"
#include "driver/gpio.h"
#include <stdint.h>
#include <stddef.h>

#pragma once

#ifdef __cplusplus
extern "C" {
#endif



//#define SLAVE_ADDRESS               0x10 // DAC_X
#define DAC_X_I2C_ADDRESS           0x10 // DAC_X
#define DAC_Y_I2C_ADDRESS           0x12 // DAC_Y
#define DAC_Z_I2C_ADDRESS           0x22 // DAC_Z

#define BQ32002_ADDR                0x68

#define I2C_I2C_GLOBAL_ADDRESS      0x73            //  Global Address

#define I2C_UPDATE_COMMAND          0x10            // Command to update (and power up) LTC2606. Output voltage will be set to the value stored in the internal register by previous write command.
#define I2C_POWER_DOWN_COMMAND      0x40            // Command to power down the LTC2606.

#define I2C_WRITE_ADDRESS(x)        (x << 1)        // I2C addres shift, to make R/W bit LOW by default

// Return error values
#define I2C_CODE_OVERFLOW           -2
#define I2C_CODE_UNDERFLOW          -3

enum i2c_write_command         // SDP-K1 GPIO number assignment
{
    write_command = 0x00,          // Command to update (and power up) LTC26X6. Output voltage will be set to the value stored in the internal register by previous write command.
    write_update_command = 0x30    // Command to write and update (and power up) the LTC26X6. The output voltage will immediate change to the value being written to the internal register.
};

struct devi2c_dev {
    /* I2C */
    //i2c_desc    *i2c_desc;
    /* Device Settings */
    uint8_t     resolution;     //LTC2606-16bits, LTC2616-14bit, LTC2626-12bits
    float       vref;           //DAC reference voltage 
    float       typical_offset; //DAC typical offset
};

struct devi2c_init_param {
    /* I2C */
    //i2c_init_param  i2c_init;
    /* Device Settings */
    uint8_t     resolution;     //LTC2606-16bits, LTC2616-14bit, LTC2626-12bits
    float       vref;           //DAC reference voltage 
    float       typical_offset; //DAC typical offset
};

//int32_t i2c_write_code(struct devi2c_dev *dev,enum i2c_write_command write_command, uint16_t dac_code);
int16_t i2c_voltage_to_code(struct devi2c_dev *device, float dac_voltage,uint16_t *code);
int32_t i2c_power_down(struct devi2c_dev *dev);
int32_t i2c_power_up(struct devi2c_dev *dev);
int32_t i2c_write_code(uint8_t dev_address,struct devi2c_dev *dev,enum i2c_write_command write_command, uint16_t dac_code);
void i2cdev_scan();
esp_err_t bq32002_read_time();
esp_err_t bq32002_set_time(uint8_t sec, uint8_t min, uint8_t hour,
                           uint8_t day, uint8_t date, uint8_t month, uint8_t year);
//esp_err_t bq32002_set_epochTime(time_t rtcTime);
//esp_err_t bq32002_read_epochTime(time_t *timeValue);

void rmt_main(void);
void ad7768_rmt_deinit(void);
void ad7768_rmt_capture_task(bool drdy_flag,int32_t *buf);



bool i2c_setup();
void set_dac_voltage(uint8_t dev_address,float voltage);

#ifdef __cplusplus
}
#endif

#endif // _I2C_MAIN_H_