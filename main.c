
#include <stdio.h>
#include <inttypes.h>
#include "sdkconfig.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_chip_info.h"
#include "esp_system.h"
#include "ad7606c.h"
#include "IU_I2C.h"
#include "esp_timer.h"

#define Num_samples 4096
extern bool i2c_init_status;
static const char *TAG = "AD7606C";
int16_t v1data[Num_samples];
int16_t v2data[Num_samples];
int16_t v3data[Num_samples];
int16_t v4data[Num_samples];
int16_t v5data[Num_samples];
int16_t v6data[Num_samples];
int16_t v7data[Num_samples];
int16_t v8data[Num_samples];

float ad7606c_to_voltage(int16_t *adc_raw, float range);
void app_main(void)
{
  uint16_t data[8];
  adc_err_t ret;
  uint8_t value;
  //___---------------------------------------I2C
  // bool i2c_init = i2c_setup();
  // i2c_init_status = i2c_init;
  // if (i2c_init == false)
  // {
  //   printf("i2c_main failed");
  //   // return false;
  // }
  // else
  // {
  //   printf("i2c_main success");
  //   // i2cdev_scan();
  //   set_dac_voltage(DAC_X_I2C_ADDRESS, 2000.0);
  //   set_dac_voltage(DAC_Y_I2C_ADDRESS, 2000.0);
  //   set_dac_voltage(DAC_Z_I2C_ADDRESS, 2000.0);
  // }

  ret = ad7606C_init();
  if (ret != AD7606_OK)
  {
    ESP_LOGI(TAG, "Failed to Initialize AD7606C ");
  }
  ad7606c_Phaseoffset(AD7606C_CH1_PHASE_REG,0xa);
  while (1)
  {

    if (ret != AD7606_OK)
    {
      ESP_LOGI(TAG, "Failed to Read data AD7606 \n");
      // return ADC_ERR_SPI_READ;
      break;
    }

    int64_t start = esp_timer_get_time();

    for (int i = 0; i < 4096; i++)
    {
      ad7606C_adcRead(data);
      v1data[i] = data[0];
      v2data[i] = data[1];
      v3data[i] = data[2];
      v4data[i] = data[3];
      v5data[i] = data[4];
      v6data[i] = data[5];
      v7data[i] = data[6];
      v8data[i] = data[7];
    }

    // printf("%d,%d,%d,%d \n",data[0],data[1],data[2],data[3]);

    int64_t end = esp_timer_get_time();

    float total_ms = (end - start) / 1000.0;
    float sample_rate = 4096 / (total_ms / 1000.0);
    float freq = (1000.0 / total_ms);
    ESP_LOGI("ADC", "Time=%.2f ms  sampling rate %.2f samples/sec  frequency = %.3f ", total_ms, sample_rate, freq);
    printf("Sample and time start \n");
    float range = 5.0;
    for (int i = 0; i < 4096; i++)
    {
      // (((float)v1data[i] / 32768.0f) * 10);
      //  printf("%.2f \n",(float)v1data[i]);
      // printf("%d,%d,%d,%d \n",v1data[i],v2data[i],v3data[i],v4data[i]);
      float v1 = ((float)v1data[i] / 32768.0f) * range;
      float v2 = ((float)v2data[i] / 32768.0f) * range;
      float v3 = ((float)v3data[i] / 32768.0f) * range;
      float v4 = ((float)v4data[i] / 32768.0f) * range;

      printf("%d, %d, %d, %d  %d, %d, %d, %d  -->   %.3f,V  %.3f,V  %.3f,V  %.3f,V\n",
             v1data[i], v2data[i], v3data[i], v4data[i],v5data[i], v6data[i], v7data[i], v8data[i],
             v1, v2, v3, v4);
      vTaskDelay(pdMS_TO_TICKS(10));
    }
    printf("Sample and Time completed \n");
    vTaskDelay(pdMS_TO_TICKS(10000));
  }
}

// float ad7606c_to_voltage(int16_t *adc_raw, float range)
// {

//   for(int i=0;i<4;i++){
//    v1data[i] =  ((float)adc_raw[i] / 32768.0f) * range;
//     printf("%d,%d,%d,%d \n", v1data[i], v2data[i], v3data[i], v4data[i]);
//   }
// }
