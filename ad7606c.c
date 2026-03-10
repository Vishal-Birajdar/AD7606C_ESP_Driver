// first read ID register
// call required function for default configuration
#include "ad7606c.h"

static bool spi_initialized = false;
static uint8_t ad7606C_initFlag = 0;
static const char *TAG = "AD7606C";

// SPI device handle
static spi_device_handle_t spi = NULL;
/*
Function Description
 Init the SPI 2 Bus for coommunication
 @return return status successfully init return true
 Fail to init return False
*/
bool spi_init(void)
{
    if (spi_initialized)
    {
        ESP_LOGW(TAG, "SPI already initialized");
        return true;
    }

    esp_err_t ret;

    spi_bus_config_t buscfg = {
        .miso_io_num = PIN_NUM_MISO,
        .mosi_io_num = PIN_NUM_MOSI,
        .sclk_io_num = PIN_NUM_CLK,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
        .max_transfer_sz = 64,
    };

    // Initialize SPI2 (HSPI)
    ret = spi_bus_initialize(SPI2_HOST, &buscfg, 0); // SPI_DMA_CH_AUTO
    if (ret != ESP_OK)
    {
        ESP_LOGE(TAG, "Failed to init SPI bus: %s", esp_err_to_name(ret));
        return false;
    }

    spi_device_interface_config_t devcfg = {
        .clock_speed_hz = SPI_MASTER_FREQ_10M, // 5000000,   // 10 MHz
        .mode = 3,                             // SPI mode 3 for ad7606C
        .spics_io_num = PIN_NUM_CS,            // CS pin
        .queue_size = 2,
        .flags = 0, // SPI_DEVICE_HALFDUPLEX, // Half duplex mode
    };

    ret = spi_bus_add_device(SPI2_HOST, &devcfg, &spi);
    if (ret != ESP_OK)
    {
        ESP_LOGE(TAG, "Failed to add SPI device: %s", esp_err_to_name(ret));
        spi_bus_free(SPI2_HOST);
        return false;
    }

    spi_initialized = true;
    ESP_LOGI(TAG, "SPI Initialized Successfully!");
    return true;
}
/*
Function Description
Reset the AD7606C Module giving pulse to the reset pin
*/
void ad7606_reset(void) // Reset ad7606c
{
    gpio_set_level(RESET, 1);
    esp_rom_delay_us(300);
    gpio_set_level(RESET, 0);
    vTaskDelay(pdMS_TO_TICKS(10));
}
/*
Function Description
General gpio init for AD7606 module
*/
void gpio_init(void) // gpio initialize for adc7606 init
{

    gpio_reset_pin(CVT);
    gpio_set_direction(CVT, GPIO_MODE_OUTPUT);

    gpio_reset_pin(BUSY);
    gpio_set_direction(BUSY, GPIO_MODE_INPUT);
    // gpio_set_pull_mode(BUSY, GPIO_PULLUP_ONLY);

    gpio_reset_pin(RESET);
    gpio_set_direction(RESET, GPIO_MODE_OUTPUT);

    //  gpio_reset_pin(SERIAL_MODE);
    //  gpio_set_direction(SERIAL_MODE, GPIO_MODE_OUTPUT);
}
/*
Function Description
Initialization of AD7606 Module
*/
adc_err_t ad7606C_init(void)
{
    vTaskDelay(pdMS_TO_TICKS(10));
    if (!spi_init())
    {
        ESP_LOGE(TAG, "SPI Init failed");
        return AD7606_ERR_NOT_INIT;
    }

    gpio_init();

    gpio_set_level(CVT, 1);
    // gpio_set_level(SERIAL_MODE, 1); // by default high in the hardware board
    ad7606_reset();

    // OS pins by default high on the hardware board
    // gpio_set_level(SERIAL_MODE, 0);
    // gpio_set_level(CVT, 1);
    // first read ID register
    // call required function for default configuration
    uint8_t id = 0;
    ad7606C_initFlag = 1;
    if (ad7606_ID(AD7606_ID_REG, &id) != AD7606_OK)
    {
        ESP_LOGE(TAG, "Failed to read ID");
        return AD7606_ERR_NOT_INIT;
    }

    // call required function for default configuration
    // Example default configuration:
    // Set all channels to +/- 10V range (default)
    // ad7606_setallchannel_Range(AD7606C_SET_SE_10_RANGE);
    ad7606_setchannel_Range(AD7606C_RANGE_CH3_CH4_REG, AD7606C_SET_DF_5_RANGE);

    // Set oversampling to 0 (no oversampling)
    set_oversamplingRate(AD7606_OVERSAMPLING_REG, AD7606C_SET_OS_BY_32);
    vTaskDelay(pdMS_TO_TICKS(10));
    ad7606_setchannel_Range(AD7606C_RANGE_CH1_CH2_REG, AD7606C_SET_DF_5_RANGE);
    //ad7606_config_Register(AD7606C_SET_DOUT_AB);

    ESP_LOGI(TAG, "AD7606C Initialized Successfully!");

    return AD7606_OK;
}

adc_err_t ad7606C_adcRead(uint16_t *data)
{

    uint8_t raw[16];
    uint8_t dummy_tx[16] = {0};
    while (gpio_get_level(BUSY))
    {
        // Wait for BUSY to go low before starting conversion
    }
    // Start conversion
    gpio_set_level(CVT, 0);
    esp_rom_delay_us(1);
    gpio_set_level(CVT, 1);

    // Read 16 bytes
    spi_transaction_t t = {0};
    t.length = 8 * 8;
    t.tx_buffer = dummy_tx;
    t.rx_buffer = raw;

    if (spi_device_transmit(spi, &t) != ESP_OK)
    {
        ESP_LOGE(TAG, "SPI read failed");
        return ADC_ERR_SPI_READ;
    }

    // Convert
    for (int i = 0; i < 4; i++)
    {
        data[i] = ((uint16_t)raw[i * 2] << 8) | raw[i * 2 + 1];
    }

    return AD7606_OK;
}

/*
Function Description
Writing a register of ad7606c
Return AD7606_ok if successful
return error message if fails to write
*/
adc_err_t ad7606C_writeRegister(uint8_t addr, uint8_t data)
{
    if (!spi_initialized || spi == NULL)
        return ADC_ERR_NOT_INITIALIZED;

    /* Build one contiguous 32-bit transfer: command frame followed by 16 clocks of zero
       Keeping CS low for the whole transfer avoids breaking the device's expected
       frame sequence which can cause some registers to not be written. */
    uint16_t frame = ((addr & 0x3F) << 8) | data;
    uint8_t tx[4] = {(uint8_t)(frame >> 8), (uint8_t)(frame & 0xFF), 0x00, 0x00};
    uint8_t rx[4] = {0};

    spi_transaction_t tr = {0};
    tr.length = 32; // bits
    tr.tx_buffer = tx;
    tr.rx_buffer = rx;

    esp_err_t ret = spi_device_transmit(spi, &tr);
    if (ret != ESP_OK)
    {
        ESP_LOGE(TAG, "SPI write failed: %s", esp_err_to_name(ret));
        return ADC_ERR_SPI_WRITE;
    }

    /* small delay to let the AD7606C update internal registers if required */
    esp_rom_delay_us(1);

    return AD7606_OK;
}

//-------------------------------------------------------------___________________________--------------------------------------
adc_err_t ad7606C_readRegister(uint8_t addr, uint8_t *value)
{
    if (!spi_initialized || spi == NULL)
        return ADC_ERR_NOT_INITIALIZED;

    if (!value)
        return ADC_ERR_INVALID_ARG;

    // Frame 1: read command
    // Bit15 = WEN=0, Bit14 = R/W=1, Bits[13:8] = ADDR, Bits[7:0] = don't care
    uint16_t cmd = (1u << 14) | ((uint16_t)(addr & 0x3F) << 8);

    uint8_t tx[4];
    tx[0] = (cmd >> 8);   // frame1 MSB
    tx[1] = (cmd & 0xFF); // frame1 LSB
    tx[2] = 0x00;         // frame2 dummy
    tx[3] = 0x00;         // frame2 dummy

    uint8_t rx[4] = {0};

    spi_transaction_t tr = {
        .length = 32, // 2 frames x 16 bits
        .tx_buffer = tx,
        .rx_buffer = rx,
    };

    esp_err_t ret = spi_device_transmit(spi, &tr);
    if (ret != ESP_OK)
    {
        ESP_LOGE(TAG, "SPI read failed: %s", esp_err_to_name(ret));
        return ADC_ERR_SPI_READ;
    }

    // Register content is on the *second* frame, LSB (bits 9..16 of total)
    *value = rx[3];

    return AD7606_OK;
}

/*
Function Description
return AD7606_ok if set successful
retunr error message if fails
completed
*/
adc_err_t ad7606_setchannel_Range(uint8_t channel, write_val_t rangetype)
{
    uint8_t reg_value = ((rangetype & 0x0F) << 4) | (rangetype & 0x0F);

    uint8_t before;
    // ad7606C_readRegister(channel, &before);
    // ESP_LOGI(TAG, "CURRENT RANGE OF CHANNEL_REG 0x%02X = 0x%02X", channel, before);

    ad7606C_writeRegister(channel, reg_value);

    uint8_t after;
    ad7606C_readRegister(channel, &after);
    ESP_LOGI(TAG, "AFTER SETTING RANGE OF CHANNEL_REG 0x%02X = 0x%02X", channel, after);

    return AD7606_OK;
}

adc_err_t ad7606_setallchannel_Range(write_val_t rangetype)
{
    // Write range to all channel range registers (0x03 to 0x06)
    // Each register controls 2 channels
    adc_err_t ret;
    uint8_t value;
    uint8_t reg_value = ((rangetype & 0x0F) << 4) | (rangetype & 0x0F);
    for (int i = 0x03; i <= 0x06; i++)
    {

        printf(" i=%x  write value %x  reg_value = %x \n", i, rangetype, reg_value);
        ret = ad7606C_writeRegister(i, reg_value);
        if (ret == AD7606_OK)
        {
            ESP_LOGI(TAG, "DATA WRITE SUCCESS");
        }
        else
        {
            ESP_LOGI(TAG, "DATA WRITE FAILURE");
        }
        ad7606C_readRegister(i, &value);
        printf(" channel range is %.2x \n", value);
    }

    return AD7606_OK;
}

adc_err_t ad7606_config_Register(write_val_t val)
{
    uint8_t rcdata;
    ad7606C_readRegister(AD7606C_CONFIG_REG, &rcdata);
    // print data recieved
    ESP_LOGI(TAG, " Config register current data %u ", rcdata);
    rcdata |= (val);

    ad7606C_writeRegister(AD7606C_CONFIG_REG, rcdata);
    // ad7606C_readRegister(AD7606C_CONFIG_REG,&rcdata);
    // print
    ESP_LOGI(TAG, " Config register New written data %u ", rcdata);
    // every time confirm to
    return AD7606_OK;
}
/*
Completed
*/
adc_err_t set_oversamplingRate(uint8_t addr, write_val_t ostype)
{
    uint8_t data;
    adc_err_t ret;
    ad7606C_readRegister(addr, &data);
    ESP_LOGI(TAG, "CURRENT OS OF CHANNEL %u ", data);
    data |= (ostype);
    ret = ad7606C_writeRegister(addr, data);
    if (ret == AD7606_OK)
    {
        ESP_LOGI(TAG, "DATA WRITE SUCCESS");
    }
    else
    {
        ESP_LOGI(TAG, "DATA WRITE FAILURE");
    }
    ESP_LOGI(TAG, "after written OS CHANNEL data %u ", data);
    return AD7606_OK;
}

adc_err_t Is_reset_detected()
{
    uint8_t rcdata;
    uint8_t rst_detct;
    ad7606C_readRegister(AD7606C_CONFIG_REG, &rcdata);
    if ((rcdata & (1 << 6)) != 0)
    {
        ad7606C_readRegister(AD7606C_STATUS_REG, &rst_detct);
        if ((rst_detct & (1 << 7)) != 0)
        {
            ESP_LOGI(TAG, "RESET HAS BEEN DETECTED ");
        }
    }
    return AD7606_OK;
}

adc_err_t Is_open_detected()
{
    uint8_t rcdata;
    uint8_t open_detct;
    uint8_t data = 0x03;
    ad7606C_writeRegister(AD7606C_OPEN_DETECT_EN_REG, AD7606C_OPEN_DETECT_ENABLE);
    ad7606C_writeRegister(AD7606C_OPEN_DETECT_QUEUE_REG, data);
    ad7606C_readRegister(AD7606C_CONFIG_REG, &rcdata);
    if ((rcdata & (1 << 6)) != 0)
    {
        ESP_LOGI(TAG, "ENTER IN CONFIG TO CHECK OPEN DTECTED ");
        ad7606C_readRegister(AD7606C_STATUS_REG, &open_detct);
        if ((open_detct & (1 << 5)) != 0)
        {
            ESP_LOGI(TAG, "OPEN CIRCUIT DETECTED..... Checking Open circuit Register...");
        }
        {
            ESP_LOGI(TAG, "NOT DETECTED OPEN !");
        }
    }
    return AD7606_OK;
}

adc_err_t Is_digital_error()
{
    uint8_t rcdata;
    uint8_t D_error;
    ad7606C_readRegister(AD7606C_CONFIG_REG, &rcdata);
    if ((rcdata & (1 << 6)) != 0)
    {
        ad7606C_readRegister(AD7606C_STATUS_REG, &D_error);
        if ((D_error & (1 << 6)) != 0)
        {
            ESP_LOGI(TAG, "ERROR PRESENT IN DIGITAL_DIAG_ERROR REGISTER");
        }
    }
    return AD7606_OK;
}
adc_err_t check_digital_error(uint8_t addr)
{
    uint8_t rcdata;
    ad7606C_writeRegister(AD7606C_DIGITAL_DIAG_EN_REG,
                          AD7606C_DIGITAL_DIAG_ENABLE);
    ad7606C_readRegister(addr, &rcdata);

    if (rcdata == 0)
    {
        ESP_LOGI(TAG, "NO digital error!!");
        return AD7606_OK;
    }
    // Bit 5: BUSY stuck high
    if (rcdata & (1 << 5))
    {
        ESP_LOGI(TAG, "Busy stuck high error. Busy line has been at high logic "
                      "level for longer than 4 μs.");
    }
    // Bit 4: SPI invalid read
    if (rcdata & (1 << 4))
    {
        ESP_LOGI(TAG, "SPI invalid read address. ");
    }
    // Bit 3: SPI invalid write
    if (rcdata & (1 << 3))
    {
        ESP_LOGI(TAG, "SPI invalid write address.");
    }
    // Bit 2: Interface CRC
    // if (rcdata & (1 << 2))
    // {
    //     ESP_LOGI(TAG, "Digital Interface CRC Error.");
    // }
    // // Bit 1: Memory Map CRC
    // if (rcdata & (1 << 1))
    // {
    //     ESP_LOGI(TAG, "Memory Map CRC Error.");
    // }
    // // Bit 0: ROM CRC
    // if (rcdata & (1 << 0))
    // {
    //     ESP_LOGI(TAG, "ROM CRC Error.");
    // }

    return AD7606_OK;
}
adc_err_t check_open_detectChannel()
{
    uint8_t rcdata;
    uint8_t data = 0x32;
    uint8_t rdata;
    ad7606C_writeRegister(AD7606C_OPEN_DETECT_QUEUE_REG, data); // automatic mode

    ad7606C_readRegister(AD7606C_OPEN_DETECT_QUEUE_REG, &rdata);

    ESP_LOGI(TAG, "Mode selected %x !!", rdata);
    ad7606C_writeRegister(AD7606C_OPEN_DETECT_EN_REG, AD7606C_OPEN_DETECT_ENABLE); // enable open dtection
    ad7606C_readRegister(AD7606C_OPEN_DETECTED_REG, &rcdata);

    if (rcdata == 0)
    {
        ESP_LOGI(TAG, "NO Open detected!!");
        return AD7606_OK;
    }

    if (rcdata & (1 << 7))
    {
        ESP_LOGI(TAG, "Analog Input 8 open detected. ");
    }

    if (rcdata & (1 << 6))
    {
        ESP_LOGI(TAG, "Analog Input 7 open detected.  ");
    }

    if (rcdata & (1 << 5))
    {
        ESP_LOGI(TAG, "Analog Input 6 open detected. ");
    }

    if (rcdata & (1 << 4))
    {
        ESP_LOGI(TAG, "Analog Input 5 open detected. ");
    }

    if (rcdata & (1 << 3))
    {
        ESP_LOGI(TAG, "Analog Input 4 open detected. ");
    }

    if (rcdata & (1 << 2))
    {
        ESP_LOGI(TAG, "Analog Input 3 open detected. ");
    }

    if (rcdata & (1 << 1))
    {
        ESP_LOGI(TAG, "Analog Input 2 open detected. ");
    }
    if (rcdata & (1 << 0))
    {
        ESP_LOGI(TAG, "Analog Input 1 open detected. ");
    }

    return AD7606_OK;
}

/*
Function Description
pass argument usinf enum write and address defined in header file
*/
adc_err_t ad7606_Gain(uint8_t addr, uint8_t write_val)
{
    uint8_t rcdata;
    ad7606C_readRegister(addr, &rcdata);
    // print data recieved
    ESP_LOGI(TAG, "Current Channel Gain %u ", rcdata);
    rcdata |= (write_val);

    ad7606C_writeRegister(addr, rcdata);
    // ad7606C_readRegister(AD7606C_CONFIG_REG,&rcdata);
    // print
    ESP_LOGI(TAG, " New Channel Gain %u", rcdata);
    // every time confirm to
    return AD7606_OK;
}
/*

Writing every channel offset, every channel have difference address
@Return It return the ad70606 write function error message
*/
adc_err_t ad7606c_offset(uint8_t addr, uint8_t write_val)
{
    uint8_t rcdata;
    ad7606C_readRegister(addr, &rcdata);
    // print data recieved
    ESP_LOGI(TAG, "Current Offset %u ", rcdata);
    rcdata |= (write_val);

    ad7606C_writeRegister(addr, rcdata);
     ad7606C_readRegister(AD7606C_CONFIG_REG,&rcdata);
    // print
    ESP_LOGI(TAG, " New Offset %u ", rcdata);
    // every time confirm to
    return AD7606_OK;
}
/*

Writing every channel offset phase, every channel have difference address
@Return It return the ad70606 write function error message
*/
adc_err_t ad7606c_Phaseoffset(uint8_t addr, uint8_t write_val)
{
    uint8_t rcdata;
    ad7606C_readRegister(addr, &rcdata);
    // print data recieved
    ESP_LOGI(TAG, "Current phase Offset %u ", rcdata);
    rcdata |= (write_val);

    ad7606C_writeRegister(addr, rcdata);
    // every time confirm to
     ad7606C_readRegister(addr, &rcdata);
    // print data recieved
    ESP_LOGI(TAG, "After Current phase Offset %u ", rcdata);
    return AD7606_OK;
}
// pass the argument @AD7606_ID_REG
adc_err_t ad7606_ID(uint8_t addr, uint8_t *rcID)
{
    adc_err_t ret = ad7606C_readRegister(addr, rcID);
    if (ret != AD7606_OK)
        return ret;

    ESP_LOGI(TAG, "ID raw = 0x%02X", *rcID);

    if (*rcID != 0x22)
    { // AD7606C-16 ID
        ESP_LOGE(TAG, "Unexpected ID (expected 0x22)");
        return ADC_ERR_INVALID_ARG;
    }

    return AD7606_OK;
}

// for ad7606 module read function
// Data is received in big-endian format (MSB first)
// ESP32 is little-endian, so we might need to swap bytes if
// spi_device_transmit doesn't handle it. However, spi_device_transmit with
// rx_buffer writes bytes as received. AD7606 sends MSB first. So data[0]
// will contain MSB of ch1, data[1] LSB of ch1? Wait, rx_buffer is
// uint16_t*. If we read into uint16_t array, the SPI driver writes bytes.
// Byte 0 (MSB) -> address 0. Byte 1 (LSB) -> address 1.
// On little endian, uint16_t val = (byte1 << 8) | byte0 ? No.
// On little endian, address 0 is LSB.

// for ad7606 module read function
