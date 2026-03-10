#include <SPI.h>

uint32_t start, stop;

#define SCALE_FACTOR 0.000152587890625
#define RD_CLK  18
#define BUSY 22
#define RESET 4
#define START_CONVERSION 21
#define CHIP_SELECT 2
#define MISO 19
#define MOSI 23
#define LED 13
#define Serial_mode  5
#define TOTAL_RAW_BYTES 16
#define RANGE   15

//SPISettings _spiSettings;
SPISettings  _spiSettings = SPISettings(5000000, MSBFIRST, SPI_MODE2);


int bytesToRead = TOTAL_RAW_BYTES;
uint16_t raw[TOTAL_RAW_BYTES];
uint16_t parsed[8];
uint16_t v1data;
uint16_t v2data;
uint16_t v3data;
uint16_t v4data;
uint16_t v5data;
uint16_t v6data;
uint16_t v7data;
uint16_t v8data;
int j = 0;
uint16_t v1adc[4096];
uint16_t v2adc[4096];
uint16_t v3adc[4096];
uint16_t v4adc[4096];
int count =0;
void setup()
{
  pinMode(BUSY, INPUT);
  pinMode(RESET, OUTPUT);
  pinMode(START_CONVERSION, OUTPUT);
  pinMode(CHIP_SELECT, OUTPUT);
  pinMode(Serial_mode, OUTPUT);
  pinMode(RANGE, OUTPUT);

  Serial.begin(115200);
  //SPI.begin(RD_CLK,MISO,MOSI,CHIP_SELECT);
  SPI.begin();
  digitalWrite(Serial_mode, LOW);
  digitalWrite(RANGE, HIGH);
  digitalWrite(START_CONVERSION, HIGH);
  digitalWrite(CHIP_SELECT, HIGH);
  digitalWrite(RESET, HIGH);
  delay(100);
  digitalWrite(RESET, LOW);
  delay(100);
}

void loop()
{
  start = micros();
  int i;
  digitalWrite(START_CONVERSION, LOW);
  delayMicroseconds(10);
  digitalWrite(START_CONVERSION, HIGH);

  while (digitalRead(BUSY) == HIGH) {
   // delayMicroseconds(1);
  }
  SPI.beginTransaction(_spiSettings);
  digitalWrite(CHIP_SELECT, LOW);
  while (bytesToRead > 0) {
    raw[TOTAL_RAW_BYTES - bytesToRead] = SPI.transfer(0x00);
   // v1adc[j] = 
    // Serial.print(raw[TOTAL_RAW_BYTES - bytesToRead],HEX);
    // Serial.print(",");
    // v1data = (raw[1] | (raw[0] << 8));
    bytesToRead--;
  }
  bytesToRead = TOTAL_RAW_BYTES;
  digitalWrite(CHIP_SELECT, HIGH);
  SPI.endTransaction();
  stop = micros();
  Serial.print("time:\t\t");
  Serial.println(stop - start);
 for(int i =0;i<TOTAL_RAW_BYTES;i++)
 {
     Serial.print(raw[i],HEX);
     Serial.print(",");
     //v1adc[i+count] = (uint16_t)(raw[1] | (uint16_t)(raw[0] << 8));
     v1data = (uint16_t)(raw[1] | (uint16_t)(raw[0] << 8));
     v1adc[j] = v1data;
     v2data = (uint16_t)(raw[3] | (uint16_t)(raw[2] << 8));
     v2adc[j] = v2data;
     v3data = (uint16_t)(raw[5] | (uint16_t)(raw[4] << 8));
     v3adc[j] = v3data;
     v4data = (uint16_t)(raw[7] | (uint16_t)(raw[6] << 8));
      v4adc[j] = v4data;
     v5data = (uint16_t)(raw[9] | (uint16_t)(raw[8] << 8));
     v6data = (uint16_t)(raw[11] | (uint16_t)(raw[10] << 8));
     v7data = (uint16_t)(raw[13] | (uint16_t)(raw[12] << 8));
     v8data = (uint16_t)(raw[15] | (uint16_t)(raw[14] << 8));
    
    
    //Serial.println(v1data,HEX);
 }
 if(j==4096)
 {
  for(int i=0;i<j;i++)
  {
    Serial.printf("%u ",v1adc[i]);
    
  }
   j=0;
 }
 
  Serial.print("\r\n");
  Serial.print("Dec data = ");
  Serial.printf("%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\n",v1data,v2data,v3data,v4data,v5data,v6data,v7data,v8data);
  delay(2000);
}


