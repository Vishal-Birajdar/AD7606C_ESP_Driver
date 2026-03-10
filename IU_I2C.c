#include <stdio.h>
#include "esp_log.h"
#include "driver/i2c.h"
//#include "IU_AD7606C.h"
//#include "IU_Utility.h"
#include "string.h"
#include <math.h>
#include "IU_I2C.h"

static const char *TAG = "IU_I2C";


extern void delay(uint32_t ms);

//extern time_t readRTCTime;
extern uint8_t rtcData[7];
extern char rtcDataStr[64];

#define I2C_MASTER_SCL_IO           21         /*!< gpio number for I2C master clock */
#define I2C_MASTER_SDA_IO           20         /*!< gpio number for I2C master data  */
#define I2C_MASTER_FREQ_HZ          100000          /*!< I2C master clock frequency */
#define I2C_MASTER_TX_BUF_DISABLE   0               /*!< I2C master doesn't need buffer */
#define I2C_MASTER_RX_BUF_DISABLE   0               /*!< I2C master doesn't need buffer */
#define SLAVE_ADDRESS               0x10 //0x4A

#define WRITE_BIT I2C_MASTER_WRITE                  /*!< I2C master write */
#define READ_BIT I2C_MASTER_READ                    /*!< I2C master read */
#define ACK_CHECK_EN                0x1             /*!< I2C master will check ack from slave*/
#define ACK_CHECK_DIS               0x0             /*!< I2C master will not check ack from slave */
#define ACK_VAL                     0x0             /*!< I2C ack value */
#define NACK_VAL                    0x1             /*!< I2C nack value */

#define FAILURE                     -1
#define SUCCESS                      0
// #define DEVICE_ID_REG_ADD           0x0F
// #define RPM_DATA_REG_ADD            0x01

int i2c_master_port = 0;

esp_err_t i2c_master_read_slave_reg(i2c_port_t i2c_num, uint8_t i2c_addr, uint8_t i2c_reg, uint8_t* data_rd, size_t size);
// esp_err_t i2c_master_write_slave_reg(i2c_port_t i2c_num, uint8_t i2c_addr, uint8_t i2c_reg, uint8_t* data_wr, size_t size);

// uint8_t tx_data[2];          // 16-bit Config register data
// uint8_t m_rawConfigBytes[5];          // 16-bit Config register data
// uint8_t  on_command[] = "LED_ON";
// uint8_t  off_command[] = "LED_OFF";

#define RPM_RESET_SIGNAL     4

bool i2c_init_status;

bool i2c_setup();
void set_dac_voltage(uint8_t dev_address,float voltage);

// Descriptor of the DAC LTC2606
struct devi2c_dev device_dac;

// Initial parameters for the DAC LTC2606 itself
struct devi2c_init_param init_params_dac = { 
		//i2c_params_dac,	// I2C parameters
		16,				// Resolution (LTC2606)
		2.5,			// Reference Voltage
		-0.001			// Typical offset
};
// ad7768_handle_t adc;

esp_err_t i2c_master_init(void)
{  
    i2c_config_t conf = {
        .mode = I2C_MODE_MASTER,
        .sda_io_num = I2C_MASTER_SDA_IO,
        .sda_pullup_en = GPIO_PULLUP_ENABLE,
        .scl_io_num = I2C_MASTER_SCL_IO,
        .scl_pullup_en = GPIO_PULLUP_ENABLE,
        .master.clk_speed = I2C_MASTER_FREQ_HZ,
        // .clk_flags = 0,          /*!< Optional, you can use I2C_SCLK_SRC_FLAG_* flags to choose i2c source clock here. */
    };
    esp_err_t err = i2c_param_config(i2c_master_port, &conf);
    if (err != ESP_OK) {
        printf("i2c_master_init->i2c_param_config() failed ! %d",err);
        return err;
    }
    return i2c_driver_install(i2c_master_port, conf.mode, I2C_MASTER_RX_BUF_DISABLE, I2C_MASTER_TX_BUF_DISABLE, 0);
}

//static esp_err_t i2c_master_send(uint8_t message[], int len)
static esp_err_t i2c_master_send(uint8_t device_add,uint8_t message[], int len)
{
    printf("Sending Message = %s", message);
    esp_err_t ret = ESP_OK; 
    i2c_cmd_handle_t cmd = i2c_cmd_link_create();    
    i2c_master_start(cmd);
    i2c_master_write_byte(cmd, device_add << 1 | WRITE_BIT, ACK_CHECK_EN);
    i2c_master_write(cmd, message, len, ACK_CHECK_EN);
    i2c_master_stop(cmd);
    
    ret = i2c_master_cmd_begin(i2c_master_port, cmd, 1000 / portTICK_PERIOD_MS);
    i2c_cmd_link_delete(cmd);
    return ret;
}

int32_t i2c_main(struct devi2c_dev *device,struct devi2c_init_param init_param)
{
    // struct devi2c_dev *dev;
    //int32_t ret=0;

    // dev = (struct devi2c_dev *)malloc(sizeof(*dev));
    // if (!dev)
    //     return -1;
    esp_err_t ret = i2c_master_init();
    if (ret != ESP_OK) {
        printf("i2c_master_init() failed ! %d",ret);
        return ret;
    }
    printf(TAG, "I2C initialized successfully");
    device->resolution = init_param.resolution;
    device->vref = init_param.vref;
    device->typical_offset = init_param.typical_offset;
    //*device = dev;
    return ret;
}

bool i2c_setup()
{
    if(i2c_init_status == false) {
        int32_t i2c_ret = i2c_main((struct devi2c_dev *)&device_dac, init_params_dac);
        if(i2c_ret == FAILURE) {
            printf( "i2c_main failed: %ld", i2c_ret);
            return false;
        }
        else {
            return true;
        }
    }
    return i2c_init_status;
}

void set_dac_voltage(uint8_t dev_address,float voltage)
{
    // DAC Shift
    int16_t dac_status=0;
    uint16_t  code =0 ;
    //uint32_t new_menu_select;//, new_dac;
    float dac_voltage = 0;
    // Gain factor of the on-board DAC buffer, to have full 5V range(ADA4807-1ARJZ)
    // Non-inverting op-amp resistor ratio => 1 + (2.7 k ohm / 2.7 k ohm)
    //voltage = 2000.0;
    //new_dac = voltage;//2000.0;
    if(i2c_init_status == true) {
        float buffer_gain =  2;
        dac_voltage = ((float)(voltage) / 1000.0) / buffer_gain;
        i2c_voltage_to_code(&device_dac, dac_voltage, &code);
        printf("Input volt: %f Set DAC voltage: %f code: %d ",voltage,dac_voltage,code);
        i2c_write_code(dev_address,&device_dac, write_update_command, code); 
        if (dac_status == SUCCESS) {
            printf("%.3f V at Shift 0x%02X output", dac_voltage * buffer_gain, dev_address);
        }
        else if (dac_status == I2C_CODE_OVERFLOW) {
            printf("%.3f V at Shift 0x%02X output, OVERFLOW!",dac_voltage * buffer_gain, dev_address);
        }
        else if (dac_status == I2C_CODE_UNDERFLOW)
            printf("%.3f V at Shift 0x%02X output, UNDERFLOW!",dac_voltage * buffer_gain, dev_address);
    }
    else {
        printf("I2C Driver not initialized !");
    }
    vTaskDelay(100);
}

void i2cdev_scan() {
    if(i2c_init_status == true) {
        printf("Scanning I2C bus...");
        for (uint8_t addr = 1; addr < 127; addr++) {
            i2c_cmd_handle_t cmd = i2c_cmd_link_create();
            i2c_master_start(cmd);
            i2c_master_write_byte(cmd, (addr << 1) | I2C_MASTER_WRITE, true);
            i2c_master_stop(cmd);
            esp_err_t ret = i2c_master_cmd_begin(i2c_master_port, cmd, (1000/portTICK_PERIOD_MS));
            i2c_cmd_link_delete(cmd);
            if (ret == ESP_OK) {
                printf("Found Device @ 0x%02X ", addr);
            }
        }
    }
    else {
        printf("I2C Driver not initialized !");
    }
    printf("Scan completed");
}

uint8_t bcd_to_dec(uint8_t val) {
    return ((val >> 4) * 10 + (val & 0x0F));
}

uint8_t dec_to_bcd(uint8_t val) {
    return ((val / 10) << 4) | (val % 10);
}

/*esp_err_t bq32002_read_time() {
    uint8_t data[7];
    esp_err_t readerr = 0;
    if(i2c_init_status == true) {
        readerr = i2c_master_read_slave_reg(i2c_master_port,BQ32002_ADDR,0x00,data,7);
        // printf("Time: %d:%d:%d %d %d %d\n",
        //        data[2], data[1],data[0],data[4], data[5],data[6]);
        if(readerr == ESP_OK) {
            printf("RTC Read Time: %02d:%02d:%02d Date: %02d/%02d/20%02d ",
                bcd_to_dec(data[2]), bcd_to_dec(data[1]), bcd_to_dec(data[0]),
                bcd_to_dec(data[4]), bcd_to_dec(data[5]), bcd_to_dec(data[6]));
            printf("RTC Read Date: %02d/%02d/20%02d Time: %02d:%02d:%02d",
                bcd_to_dec(data[4]), bcd_to_dec(data[5]), bcd_to_dec(data[6]),bcd_to_dec(data[2]), bcd_to_dec(data[1]), bcd_to_dec(data[0]));
            for(int i=0;i<7;i++) {
                rtcData[i] = data[i];
            }
            sprintf(rtcDataStr,"RTC Date: %02d/%02d/20%02d Time: %02d:%02d:%02d",bcd_to_dec(data[4]), bcd_to_dec(data[5]), bcd_to_dec(data[6]),bcd_to_dec(data[2]), bcd_to_dec(data[1]), bcd_to_dec(data[0]));
            printf("%s",rtcDataStr);
        }
        else {
            printf("Failed to read RTC Time"); 
        }
    }
    else {
        printf("I2C Driver not initialized !");
        readerr = -1;
    }    
    return readerr;
}*/

/*esp_err_t bq32002_read_epochTime(time_t *timeValue) {
    uint8_t data[7];
    esp_err_t readerr = 0;
    if(i2c_init_status == true) {
        readerr = i2c_master_read_slave_reg(i2c_master_port,BQ32002_ADDR,0x00,data,7);
        // printf("Time: %d:%d:%d %d %d %d\n",
        //        data[2], data[1],data[0],data[4], data[5],data[6]);
        if(readerr == ESP_OK) {
            printf("RTC Read Time: %02d:%02d:%02d Date: %02d/%02d/20%02d ",
                bcd_to_dec(data[2]), bcd_to_dec(data[1]), bcd_to_dec(data[0]),
                bcd_to_dec(data[4]), bcd_to_dec(data[5]), bcd_to_dec(data[6]));
            printf("RTC Read Date: %02d/%02d/20%02d Time: %02d:%02d:%02d",           
                bcd_to_dec(data[4]), bcd_to_dec(data[5]), bcd_to_dec(data[6]),bcd_to_dec(data[2]), bcd_to_dec(data[1]), bcd_to_dec(data[0]));

            for(int i=0;i<7;i++) {
                rtcData[i] = data[i];
            }

            struct tm rtc_tm;
            rtc_tm.tm_sec  = bcd_to_dec(data[0]);
            rtc_tm.tm_min  = bcd_to_dec(data[1]);
            rtc_tm.tm_hour = bcd_to_dec(data[2]);
            rtc_tm.tm_mday = bcd_to_dec(data[4]);
            rtc_tm.tm_mon  = bcd_to_dec(data[5]) - 1;   // struct tm months are 0–11 
            rtc_tm.tm_year = bcd_to_dec(data[6]) + 100;  // struct tm years since 1900
            readRTCTime = mktime(&rtc_tm);
            //readRTCTime = (time_t)epoch;
            double rtcDatetime = (double)readRTCTime;
            //printf("RTC Read EPOCH Time1: %.3f",(double)readRTCTime);
            time_t timeIST = (time_t)readRTCTime + 19800;
            *timeValue = readRTCTime;
            printf("RTC Read EPOCH Time (UTC): %.3f %s ",rtcDatetime,ctime(&(readRTCTime)));
            printf("RTC Read EPOCH Time (IST): %.3f %s ",(rtcDatetime+19800),ctime(&(timeIST)));
        }
        else {
            printf("Failed to read RTC Time");
            readRTCTime = (time_t)1524017173.00;
            *timeValue = readRTCTime;
        }
    }
    else {
        printf("I2C Driver not initialized !");
        *timeValue = 0;
        readerr = -1;
    }    
    return readerr;
}

esp_err_t bq32002_set_epochTime(time_t rtcTime)
{
    esp_err_t ret = 0;
    //time_t epoch = rtcTime + 19800;   // Still UTC-based, but shifted to IST
    if(i2c_init_status == true) {
        struct tm *ist_tm = gmtime(&rtcTime);
        printf("mtime hour: %d min:%d sec:%d",ist_tm->tm_hour,ist_tm->tm_min,ist_tm->tm_sec);
        printf("mtime wday: %d",ist_tm->tm_wday);
        printf("mtime day:%d month:%d year:%d",ist_tm->tm_mday,ist_tm->tm_mon,ist_tm->tm_year);
        ist_tm->tm_mon = ist_tm->tm_mon + 1;  // 0-11 + 1
        ist_tm->tm_year = ist_tm->tm_year + 1900;  // Years since 1900
        ist_tm->tm_year = ist_tm->tm_year % 100;
        // if(ist_tm->tm_year == 2025) {
        //     printf("mtime timeinfo.tm_year:%d",ist_tm->tm_year%100);
        //     ist_tm->tm_year = 25;
        //     printf("mtime timeinfo.tm_year:%d",ist_tm->tm_year);
        // }
        printf("mtime timeinfo.tm_year:%d",ist_tm->tm_year);
        //bq32002_set_time(ist_tm->tm_sec,ist_tm->tm_min,ist_tm->tm_hour,ist_tm->tm_wday,ist_tm->tm_mday,ist_tm->tm_mon,ist_tm->tm_year);    
        uint8_t data[7] = {
            dec_to_bcd(ist_tm->tm_sec),
            dec_to_bcd(ist_tm->tm_min),
            dec_to_bcd(ist_tm->tm_hour),
            dec_to_bcd(ist_tm->tm_wday),
            dec_to_bcd(ist_tm->tm_mday),
            dec_to_bcd(ist_tm->tm_mon),
            dec_to_bcd(ist_tm->tm_year)
        };
        printf( "bq32002_set_time %d %d %d %d %d %d %d",data[0],data[1],data[2],data[3],data[4],data[5],data[6]);
        i2c_cmd_handle_t cmd = i2c_cmd_link_create();
        i2c_master_start(cmd);
        i2c_master_write_byte(cmd, (BQ32002_ADDR << 1) | I2C_MASTER_WRITE, true);
        i2c_master_write_byte(cmd, 0x00, true); // Start at seconds register
        i2c_master_write(cmd, data, sizeof(data), true);
        i2c_master_stop(cmd);
        ret = i2c_master_cmd_begin(i2c_master_port, cmd, pdMS_TO_TICKS(1000));
        if(ret!= ESP_OK) {
            printf( "bq32002_set_time i2c_master_cmd_begin error: %d",ret);
        }
        i2c_cmd_link_delete(cmd);
    }
    else {
        printf("I2C Driver not initialized !");
        ret = -1;
    }
    return ret;
}

esp_err_t bq32002_set_time(uint8_t sec, uint8_t min, uint8_t hour,
                           uint8_t day, uint8_t date, uint8_t month, uint8_t year) {
    esp_err_t ret = 0;
    if(i2c_init_status == true) {
        uint8_t data[7] = {
            dec_to_bcd(sec),
            dec_to_bcd(min),
            dec_to_bcd(hour),
            dec_to_bcd(day),
            dec_to_bcd(date),
            dec_to_bcd(month),
            dec_to_bcd(year)
        };
        printf( "bq32002_set_time %d %d %d %d %d %d %d",data[0],data[1],data[2],data[3],data[4],data[5],data[6]);
        i2c_cmd_handle_t cmd = i2c_cmd_link_create();
        i2c_master_start(cmd);
        i2c_master_write_byte(cmd, (BQ32002_ADDR << 1) | I2C_MASTER_WRITE, true);
        i2c_master_write_byte(cmd, 0x00, true); // Start at seconds register
        i2c_master_write(cmd, data, sizeof(data), true);
        i2c_master_stop(cmd);
        ret = i2c_master_cmd_begin(i2c_master_port, cmd, pdMS_TO_TICKS(1000));
        if(ret!= ESP_OK) {
            printf( "bq32002_set_time i2c_master_cmd_begin error: %d",ret);
        }
        i2c_cmd_link_delete(cmd);
    }
    else {
        printf("I2C Driver not initialized !");
        ret = -1;
    }    
    return ret;
}*/


/**
 * Write code to LTC26X6 - DAC
 * @param dev               The device structure.
 * @param dac_command       Command for the DAC
 *                          Accepted values:    write_command
 *                                              write_update_command
 *
 * @param dac_code          16-bit DAC output voltage code
 * @return 0 in case of success, negative error code otherwise.
 */
int32_t i2c_write_code(uint8_t dev_address,struct devi2c_dev *dev,
               enum i2c_write_command write_command, uint16_t dac_code)
{
    uint8_t data[3];

    data[0] = write_command;      // Write command
    data[1] = dac_code >> 8;       // MSB code
    data[2] = dac_code & 0x00FF;  // LSB code

    esp_err_t ret = i2c_master_send(dev_address,data, 3);
    if(ret != ESP_OK) {
        printf("i2c_write_code failed ! %d \n",ret);
        return FAILURE;
    }
    return SUCCESS;
    //return(i2c_write(dev->i2c_desc, data, 3, 1));
}

/**
 * Calculates an LTC26X6 DAC code for the desired output voltage.
 * Based on the desired output voltage, the offset, and lsb parameters, return the corresponding DAC code that should be written to the LTC26X6.
 * @param dac_voltage       Desired output voltage
 * @param *code             Returned DAC code
 * @return 0 in case of success, negative error code otherwise.
 */
int16_t i2c_voltage_to_code(struct devi2c_dev *device, float dac_voltage,uint16_t *code)
{
    uint32_t i2c_full_scale = (2 << device->resolution) - 1;
    // The LTC26X6 least significant bit value with given voltage reference
    float   i2c_lsb = (float)(device->vref/i2c_full_scale); 
    int32_t dac_code, ret;
    float float_code;
    
    // 1) Calculate the DAC code: (DAC voltage/LSB)- typical offset volatge
    float_code = (dac_voltage / i2c_lsb) - device->typical_offset;
    // 2) Round
    float_code = (float_code > (floor(float_code) + 0.5)) ? ceil(float_code) : floor(float_code); 
    // 3) Convert to unsigned integer      
    dac_code = (int32_t)(float_code);                                                                   

    if(dac_code >  i2c_full_scale) { 
        // Requesetd voltage is bigger than reference voltage  
        // Return fullscale code                                                         
        dac_code =  i2c_full_scale; 
        // Return Overflow error                                                                              
        ret = I2C_CODE_OVERFLOW;
    } else if(dac_code < 0) {  
        // Requested voltage is lower than offset voltage                                                                                                      
        dac_code = 0;     
        // Return Underflow error                                                                              
        ret = I2C_CODE_UNDERFLOW;
    } else // Requestedd volage is in supported range                                                                                               
        ret = SUCCESS;

    *code = ((uint16_t)(dac_code));
    return ret;
}

/**
 * Power down the device
 * @param device - The device structure.
 * @return 0 in case of success, negative error code otherwise.
 */
int32_t i2c_power_down(struct devi2c_dev *dev)
{
    uint8_t command = I2C_POWER_DOWN_COMMAND;
    esp_err_t ret = i2c_master_send(DAC_X_I2C_ADDRESS,&command, 1);
    if(ret != ESP_OK) {
        printf("i2c_power_down failed ! %d \n",ret);
        return FAILURE;
    }
    return SUCCESS;    
    //return (i2c_write(dev->i2c_desc, &command, 1, 1));
}

/**
 * Power up the device
 * @param device - The device structure.
 * @return 0 in case of success, negative error code otherwise.
 */
int32_t i2c_power_up(struct devi2c_dev *dev)
{
    uint8_t command = I2C_UPDATE_COMMAND;
    esp_err_t ret = i2c_master_send(DAC_X_I2C_ADDRESS,&command, 1);
    if(ret != ESP_OK) {
        printf("i2c_power_up failed ! %d \n",ret);
        return FAILURE;
    }
    return SUCCESS;
    //return (i2c_write(dev->i2c_desc, &command, 1, 1));
}

esp_err_t i2c_master_read_slave_reg(i2c_port_t i2c_num, uint8_t i2c_addr, uint8_t i2c_reg, uint8_t* data_rd, size_t size)
{
    if (size == 0) {
        return ESP_OK;
    }
    i2c_cmd_handle_t cmd = i2c_cmd_link_create();
    esp_err_t ret = i2c_master_start(cmd);
    if(ret != ESP_OK) {
        printf("i2c_master_read_slave_reg->i2c_master_start failed ! %d \n",ret);
        return ret;
    }
    // first, send device address (indicating write) & register to be read
    i2c_master_write_byte(cmd, ( i2c_addr << 1 | WRITE_BIT), ACK_CHECK_EN);
    // send register we want
    i2c_master_write_byte(cmd, i2c_reg, ACK_CHECK_EN);
    // Send repeated start
    i2c_master_start(cmd);
    if(ret != ESP_OK) {
        printf("i2c_master_read_slave_reg->i2c_master_start failed ! %d \n",ret);
        return ret;
    }
    // now send device address (indicating read) & read data
    i2c_master_write_byte(cmd, ( i2c_addr << 1 ) | READ_BIT, ACK_CHECK_EN);
    if (size > 1) {
        i2c_master_read(cmd, data_rd, size - 1, (i2c_ack_type_t) ACK_VAL);
    }
    i2c_master_read_byte(cmd, data_rd + size - 1,(i2c_ack_type_t) NACK_VAL);
    i2c_master_stop(cmd);
    ret = i2c_master_cmd_begin(i2c_num, cmd, 1000 / portTICK_PERIOD_MS);
    if(ret != ESP_OK) {
        printf("i2c_master_read_slave_reg->i2c_master_cmd_begin failed ! %d \n",ret);
    }
    i2c_cmd_link_delete(cmd);
    return ret;
}

// esp_err_t i2c_master_write_slave_reg(i2c_port_t i2c_num, uint8_t i2c_addr, uint8_t i2c_reg, uint8_t* data_wr, size_t size)
// {
//     i2c_cmd_handle_t cmd = i2c_cmd_link_create();
//     i2c_master_start(cmd);
//     // first, send device address (indicating write) & register to be written
//     i2c_master_write_byte(cmd, ( i2c_addr << 1 ) | WRITE_BIT, ACK_CHECK_EN);
//     // send register we want
//     i2c_master_write_byte(cmd, i2c_reg, ACK_CHECK_EN);
//     // write the data
//     i2c_master_write(cmd, data_wr, size, ACK_CHECK_EN);
//     i2c_master_stop(cmd);
//     esp_err_t ret = i2c_master_cmd_begin(i2c_num, cmd, 1000 / portTICK_RATE_MS);
//     i2c_cmd_link_delete(cmd);
//     return ret;
// }