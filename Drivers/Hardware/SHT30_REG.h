#define CRC_Polynomial 				0x31   //CRC校验多项式
#define SHT30_ADDR     				0x44   //从机默认地址
#define SHT30_W_ADDR   				0x88   //指定地址写
#define SHT30_R_ADDR   				0x89   //指定地址读 
#define SHT30_CLK_ON   				0x2c	  //时钟开启高八位
#define SHT30_CLK_OFF  				0x24	  //时钟关闭高八位

/*HR  Hight Repeatability
  MR  Middle Repeatability
  LR  Low Repeatability
  低八位
 */
#define SHT30_CLK_ON_HR 			0x06	  
#define SHT30_CLK_ON_MR				0x0d
#define SHT30_CLK_ON_LR				0x10
#define SHT30_CLK_OFF_HR 			0x00
#define SHT30_CLK_OFF_MR			0x0b
#define SHT30_CLK_OFF_LR			0x16