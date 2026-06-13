 #include "SW_I2C.h"
 #include "stm32f1xx_hal.h"
 #include "SHT30_REG.h"
 #include "cmsis_os2.h"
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
   /*
	初始值 ：0xFF
	多项式：0x31
 */
 uint8_t SHT30_CRC8(uint8_t *data, uint8_t len)
  {
      uint8_t crc = 0xFF; //
      for (uint8_t i = 0; i < len; i++) {
          crc ^= data[i];
          for (uint8_t b = 0; b < 8; b++)
              crc = (crc & 0x80) ? (crc << 1) ^ 0x31 : (crc << 1);
      }
      return crc;
  }
 /*
	@brief:单次测量，时钟关闭，高重复性模式
	@arg:无
	@retval:无
 */
 
void SHT30_SingleShot(void){
	SWI2C_Start();
	SWI2C_SendByte(SHT30_W_ADDR);
	SWI2C_ReceiveAck();
	SWI2C_SendByte(SHT30_CLK_OFF);
	SWI2C_ReceiveAck();
	SWI2C_SendByte(SHT30_CLK_OFF_HR);
	SWI2C_ReceiveAck();
	SWI2C_Stop();
} 
  
SHT30_Status SHT30_ReadData(SHT30_DataTypeDef * data){
	SHT30_SingleShot();
	osDelay(20);
	SWI2C_Start();
	SWI2C_SendByte(SHT30_R_ADDR);
	SWI2C_ReceiveAck();
	data->Temp_MSB = SWI2C_ReceiveByte();
	SWI2C_SendAck(0);
	data->Temp_LSB = SWI2C_ReceiveByte();
	SWI2C_SendAck(0);
	data->Temp_CRC = SWI2C_ReceiveByte();
	SWI2C_SendAck(0);
	data->Humi_MSB = SWI2C_ReceiveByte();
	SWI2C_SendAck(0);
	data->Humi_LSB = SWI2C_ReceiveByte();
	SWI2C_SendAck(0);
	data->Humi_CRC = SWI2C_ReceiveByte();
	SWI2C_SendAck(1);
	SWI2C_Stop();
    uint8_t Temp_Buff[2] = {data->Temp_MSB,data->Temp_LSB};
	uint8_t Humi_Buff[2] = {data->Humi_MSB,data->Humi_LSB};
	if( SHT30_CRC8(Temp_Buff,2) != data->Temp_CRC){
		return SHT30_CRC_ERROR;
	}
	if( SHT30_CRC8(Humi_Buff,2) != data->Humi_CRC){
		return SHT30_CRC_ERROR;
	}

	return SHT30_OK;
 }

