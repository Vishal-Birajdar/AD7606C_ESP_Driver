#ifndef AD7606C_H
#define AD7606C_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/spi_master.h"
#include "driver/gpio.h"
#include "sdkconfig.h"
#include "esp_log.h"
#include "esp_err.h"
#include "esp_rom_sys.h"

#define PIN_NUM_CS GPIO_NUM_7
#define PIN_NUM_MISO GPIO_NUM_8
#define PIN_NUM_CLK GPIO_NUM_9
#define PIN_NUM_MOSI GPIO_NUM_10

#define CVT GPIO_NUM_6
#define BUSY GPIO_NUM_12
#define RESET GPIO_NUM_16
// #define SERIAL_MODE     GPIO_NUM_22

#define ESP_HOST VSPI_HOST
#define ESP_ERR_BASE 0x1000

#define AD7606C_STATUS_REG 0x01U
#define AD7606C_CONFIG_REG 0x02U
#define AD7606C_RANGE_CH1_CH2_REG 0x03U
#define AD7606C_RANGE_CH3_CH4_REG 0x04U
#define AD7606C_RANGE_CH5_CH6_REG 0x05U
#define AD7606C_RANGE_CH7_CH8_REG 0x06U
#define AD7606C_BANDWIDTH_REG 0X07U
#define AD7606_OVERSAMPLING_REG 0X08U
#define AD7606C_CH1_GAIN_REG 0X09U
#define AD7606C_CH2_GAIN_REG 0X0AU
#define AD7606C_CH3_GAIN_REG 0X0BU
#define AD7606C_CH4_GAIN_REG 0X0CU
#define AD7606C_CH5_GAIN_REG 0X0DU
#define AD7606C_CH6_GAIN_REG 0X0EU
#define AD7606C_CH7_GAIN_REG 0X0FU
#define AD7606C_CH8_GAIN_REG 0X10U
#define AD7606_CH1_OFFSET_REG 0X11U
#define AD7606_CH2_OFFSET_REG 0X12U
#define AD7606_CH3_OFFSET_REG 0X13U
#define AD7606_CH4_OFFSET_REG 0X14U
#define AD7606_CH5_OFFSET_REG 0X15U
#define AD7606_CH6_OFFSET_REG 0X16U
#define AD7606_CH7_OFFSET_REG 0X17U
#define AD7606_CH8_OFFSET_REG 0X18U
#define AD7606C_CH1_PHASE_REG 0X19U
#define AD7606C_CH2_PHASE_REG 0X1AU
#define AD7606C_CH3_PHASE_REG 0X1BU
#define AD7606C_CH4_PHASE_REG 0X1CU
#define AD7606C_CH5_PHASE_REG 0X1DU
#define AD7606C_CH6_PHASE_REG 0X1EU
#define AD7606C_CH7_PHASE_REG 0X1FU
#define AD7606C_CH8_PHASE_REG 0X20U
#define AD7606C_DIGITAL_DIAG_EN_REG 0X21U
#define AD7606C_DIGITAL_DIAG_ERR_REG 0X22U
#define AD7606C_OPEN_DETECT_EN_REG 0X23U
#define AD7606C_OPEN_DETECTED_REG 0X24U
#define AD7606C_DIAGNSTIC_MUX_CH1_2_REG 0X28U
#define AD7606C_DIAGNSTIC_MUX_CH3_4_REG 0X29U
#define AD7606C_DIAGNSTIC_MUX_CH5_6_REG 0X2AU
#define AD7606C_DIAGNSTIC_MUX_CH7_8_REG 0X2BU
#define AD7606C_OPEN_DETECT_QUEUE_REG 0X2CU
#define AD7606C_FS_CLK_COUNTER_REG 0X2DU
#define AD7606C_OS_CLK_COUNTER_REG 0X2EU
#define AD7606_ID_REG 0X2FU

#define DIGITAL_DIAG_ERROR
#define OPEN_DETECTEDU

typedef enum
{
    AD7606_OK = ESP_OK,
    ADC_ERR_SPI_READ = (ESP_ERR_BASE + 1),
    ADC_ERR_TIMEOUT = (ESP_ERR_BASE + 2),
    ADC_ERR_BUSY_STUCK = (ESP_ERR_BASE + 3),
    ADC_ERR_INVALID_ARG = (ESP_ERR_BASE + 5),
    ADC_ERR_NOT_INITIALIZED = (ESP_ERR_BASE + 6),
    ADC_ERR_SPI_WRITE = (ESP_ERR_BASE + 7),
    ADC_ERR_REG_WRITE_FAIL = (ESP_ERR_BASE + 8),
    AD7606_ERR_NOT_INIT = (ESP_ERR_BASE + 9),
    AD7606_INVALID_RANGE = (ESP_ERR_BASE + 10)

} adc_err_t;

typedef enum
{
    AD7606C_SET_STATUS_HEADER   = 0X48U,
    AD7606C_SET_EXT_OS_CLK      = 0X28U,
    AD7606C_SET_DOUT_A          = 0X00U,
    AD7606C_SET_DOUT_AB         = 0X08U,
    AD7606C_SET_DOUT_ABCD       = 0X10U,
    AD7606C_SET_DOUT_A_H        = 0X18U,
    AD7606C_SET_NORMAL_OPMODE   = 0X01U,
    AD7606C_SET_STANDBY_OPMODE  = 0X09U,
    AD7606C_SET_AUTSTDBY_OPMODE = 0x0AU,
    AD7606C_SET_SHUTDOWN_OPMODE = 0X0BU,
    AD7606C_SET_SE_2_5_RANGE    = 0X00U,
    AD7606C_SET_SE_5_RANGE      = 0x1U,
    AD7606C_SET_SE_10_RANGE     = 0X3U,
    AD7606C_SET_SE_12_5_RANGE   = 0X4U,
    AD7606C_SET_SE_0_5_RANGE    = 0X5U,
    AD7606C_SET_SE_0_10_RANGE   = 0X6U,
    AD7606C_SET_SE_0_12_5_RANGE = 0X7U,
    AD7606C_SET_DF_5_RANGE_CH   = 0X8U,
    AD7606C_SET_DF_5_RANGE      = 0X8U,
    AD7606C_SET_DF_10_RANGE     = 0X9U,
    AD7606C_SET_DF_12_5_RANGE   = 0XAU,
    AD7606C_SET_DF_20_RANGE     = 0XBU,
    AD7606C_SET__BANDWIDTH      = 0XFFU,
    AD7606C_SET_OS_PAD          = 0XF0U,
    AD7606C_SET_NO_OS_RATIO     = 0X00U,
    AD7606C_SET_OS_BY_2         = 0X01U,
    AD7606C_SET_OS_BY_4         = 0X02U,
    AD7606C_SET_OS_BY_8         = 0X03U,
    AD7606C_SET_OS_BY_16        = 0x04U,
    AD7606C_SET_OS_BY_32        = 0x05U,
    AD7606C_SET_OS_PAD_BY_32    = 0xF5U,
    AD7606C_SET_OS_BY_64        = 0X06U,
    AD7606C_SET_OS_BY_128       = 0X07U,
    AD7606C_SET_OS_BY_256       = 0X08U,
    AD7606C_SET_OS_PAD_BY_256   = 0XF8U,
    AD7606C_DIGITAL_DIAG_ENABLE = 0xFFU,
    AD7606C_OPEN_DETECT_ENABLE  = 0XFFU,
    AD706C_SET_CH_GAIN          = 0X3FU,
    AD7606C_DEFAULT_GAIN        = 0,
    AD7606C_SET_CH_OFFSET       = 0XFFU,
    AD7606C_SET_CH_PHASE_OFFSET = 0XFFU,

} write_val_t;

// Function declarations
adc_err_t ad7606C_init(void);
bool spi_init(void);
void ad7606_reset(void);
void gpio_init(void);
adc_err_t ad7606C_adcRead(uint16_t *data);


adc_err_t ad7606C_readRegister(uint8_t addr, uint8_t *value);
adc_err_t ad7606C_writeRegister(uint8_t addr, uint8_t regval);
adc_err_t ad7606_setchannel_Range(uint8_t channel, write_val_t rangetype);
adc_err_t ad7606_setallchannel_Range(write_val_t rangetype);
adc_err_t ad7606_config_Register(write_val_t data);
adc_err_t set_oversamplingRate(uint8_t addr, write_val_t ostype);
adc_err_t ad7606_Gain(uint8_t addr, uint8_t write_val);
adc_err_t ad7606c_offset(uint8_t addr, uint8_t write_val);
adc_err_t ad7606c_Phaseoffset(uint8_t addr, uint8_t write_val);
adc_err_t Is_digital_error();
adc_err_t Is_open_detected();
adc_err_t Is_reset_detected();
adc_err_t ad7606_ID(uint8_t addr, uint8_t *rcID);
adc_err_t check_digital_error(uint8_t addr);
adc_err_t check_open_detectChannel();
#endif // AD7606C_H