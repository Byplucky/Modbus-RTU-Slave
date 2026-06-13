#ifndef __SHT30_H__
#define __SHT30_H__

 typedef struct {
	uint8_t Temp_MSB;
	uint8_t	Temp_LSB;
	uint8_t	Temp_CRC;
	uint8_t	Humi_MSB;
	uint8_t Humi_LSB;
	uint8_t Humi_CRC;
 }SHT30_DataTypeDef;
 
 
 typedef enum {
      SHT30_OK = 0,
      SHT30_CRC_ERROR
  } SHT30_Status;
SHT30_Status SHT30_ReadData(SHT30_DataTypeDef * data);

#endif