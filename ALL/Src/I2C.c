#include "stm32f30x.h"
#include "I2C.h"
#include "Version.h"
#include "TouchPad.h"
#include "Process.h"
#include "Drive.h"
#include "Func.h"
#include "Draw.h"
#include "Bios.h"
#include "Menu.h"
#include "Disk.h"
#include "LCD.h"
#include "FAT12.h"
#include "File.h"
#include "Math.h"
#include "Drive.h"

#define SDA          GPIO_Pin_9
#define	SCL          GPIO_Pin_8
#define HIGH         1
#define LOW          0
#define SDA_VAL      GPIO_ReadInputDataBit(GPIOB, SDA)
#define SCL_VAL      GPIO_ReadInputDataBit(GPIOB, SCL)
#define I2C_MORE     1
#define I2C_LAST     0
#define I2C_TIMEOUT  255
#define FAILURE      0
#define SUCCEED      1

static void I2C_Set(u16 Pin, u8 Status);
static void I2C_Stopt(void);
static void I2C_Start(void);
static u8   I2C_RD_Byte(u8 More);
static u8   I2C_WR_Byte(u8 Data);

/*******************************************************************************

*******************************************************************************/
void Delay_uS(vu32 uS)
{
  vu32 us;
  us = uS;
  while(us) us--;
}
/*******************************************************************************

*******************************************************************************/
void I2C_Set(u16 Pin, u8 Status)
{
  if(Status == HIGH) GPIO_SetBits  (GPIOB, Pin);
  if(Status == LOW)  GPIO_ResetBits(GPIOB, Pin);
}
/*******************************************************************************

*******************************************************************************/
void I2C_Start(void)
{
  GPIO_InitTypeDef  GPIO_InitStructure;

  GPIO_InitStructure.GPIO_Pin   = SCL | SDA;
  GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_OUT;
  GPIO_InitStructure.GPIO_OType = GPIO_OType_OD;
  GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
  GPIO_Init       (GPIOB, &GPIO_InitStructure);

  I2C_Set(SCL, LOW);  // SCL low
  I2C_Set(SDA, HIGH); // SDA float, set as output high
  I2C_Set(SCL, HIGH); // SCL high
  Delay_uS(5);
  I2C_Set(SDA, LOW);  // SDA high->low while sclk high, S state occur...
  Delay_uS(5);
  I2C_Set(SCL, LOW);  // SCL low
}
/*******************************************************************************

*******************************************************************************/
void I2C_Stopt(void)
{
  I2C_Set(SCL, LOW);  // SCL low
  I2C_Set(SDA, LOW);  // SDA low
  Delay_uS(5);
  I2C_Set(SCL, HIGH); // SCL high
  Delay_uS(5);
  I2C_Set(SDA, HIGH); // SDA low->high while sclk high, P state occur
  Delay_uS(5);
  I2C_Set(SCL, LOW);  //  SCL low
  Delay_uS(5);
}
/*******************************************************************************

*******************************************************************************/
u8 I2C_WR_Byte(u8 Data)
{
  u8 i = 8;

  while(i--){ 			            //send out a bit by sda line.
    I2C_Set(SCL, LOW);                  // sclk low
    if(Data & 0x80) I2C_Set(SDA, HIGH); // send bit is 1
    else            I2C_Set(SDA, LOW);  // send bit is 0
    Delay_uS(5);
    I2C_Set(SCL, HIGH);                 // SCL high
	Delay_uS(5);
    Data <<=1;			            // left shift 1 bit, MSB send first.
  }
  I2C_Set(SCL, LOW);                    // SCL low
  I2C_Set(SDA, HIGH);                   // SDA set as input
  for(i=I2C_TIMEOUT; i!=0; i--){	    // wait for sda low	to receive ack
    Delay_uS(5);
    if (!SDA_VAL){
      I2C_Set(SCL, HIGH);               // SCL high
      Delay_uS(5);
      I2C_Set(SCL, LOW);                // SCL_LOW();
      Delay_uS(5);
      return SUCCEED;
    }
  }
  return FAILURE;
}
/*******************************************************************************

*******************************************************************************/
u8 I2C_RD_Byte(u8 More)
{
  u8 i = 8, Byte = 0;

  I2C_Set(SDA, HIGH);             // SDA set as input
  while(i--){
    I2C_Set(SCL, LOW);            // SCL low
    Delay_uS(5);
    I2C_Set(SCL, HIGH);           // SCL high
    Delay_uS(5);
    Byte <<=1;				          //recv a bit
    if (SDA_VAL) Byte |= 0x01;
  }
  I2C_Set(SCL, LOW);
  if(!More)	I2C_Set(SDA, HIGH);   //last byte, send nack.
  else		I2C_Set(SDA, LOW);    //send ack
  Delay_uS(5);
  I2C_Set(SCL, HIGH);             // SCL_HIGH();
  Delay_uS(5);
  I2C_Set(SCL, LOW);
  return Byte;
}
/*******************************************************************************

*******************************************************************************/
u8 I2C_PageWrite(u8* pBuf, u16 NumByte,u8 DeviceAddr )
{
  u8 status;
  I2C_Start();
  status = I2C_WR_Byte(DeviceAddr);
  while(NumByte--) status = I2C_WR_Byte(*pBuf++);
  I2C_Stopt();
  return status;
}
/*******************************************************************************

*******************************************************************************/
u8 I2C_PageRead(u8* pBuf,  u16 NumByte,u8 DeviceAddr, u8 ReadAddr)
{
  u8 status;
  I2C_Start();
  status = I2C_WR_Byte(DeviceAddr);
  status = I2C_WR_Byte(ReadAddr);
  I2C_Start();
  status = I2C_WR_Byte((DeviceAddr)|1);
  while(NumByte--){
    if(NumByte) *pBuf++ = I2C_RD_Byte(I2C_MORE);
    else	  	*pBuf++ = I2C_RD_Byte(I2C_LAST);
  }
  I2C_Stopt();
  return status;
}
/*******************************************************************************

*******************************************************************************/
u16 I2C_Write(u8 DevID, u8 Addr, u8 Data)
{
  u8 Temp[2];
  Temp[0] =  Addr;
  Temp[1] =  Data;
  if(I2C_PageWrite(Temp,2,DevID))return 0; //SUCCEED
  else return 1;                            //FAILURE
}
/*******************************************************************************

*******************************************************************************/
u16 I2C_Read(u8 DevID, u8 Addr, u8* pBuf, u16 n)
{
  if(I2C_PageRead(pBuf,  n, DevID, Addr))return 0;
  else return 1;
}
/*******************************************************************************
  SpiConfig : SPI  port initializtion
*******************************************************************************/
void SPI_Config(void)
{
  SPI_InitTypeDef     SPI_InitStructure;
  
  SPI_InitStructure.SPI_Direction         = SPI_Direction_2Lines_FullDuplex;
  SPI_InitStructure.SPI_Mode              = SPI_Mode_Master;
  SPI_InitStructure.SPI_DataSize          = SPI_DataSize_8b;
  SPI_InitStructure.SPI_CPOL              = SPI_CPOL_High;
  SPI_InitStructure.SPI_CPHA              = SPI_CPHA_2Edge;
  SPI_InitStructure.SPI_NSS               = SPI_NSS_Soft;
  SPI_InitStructure.SPI_BaudRatePrescaler = SPI_BaudRatePrescaler_4;
  SPI_InitStructure.SPI_FirstBit          = SPI_FirstBit_MSB;
  SPI_InitStructure.SPI_CRCPolynomial     = 7;
  SPI_Init(SPIx, &SPI_InitStructure);
  
  SPI_RxFIFOThresholdConfig(SPIx, SPI_RxFIFOThreshold_QF);
  SPI_Cmd(SPIx, ENABLE);
  
  ExtFlash_CS_HIGH();
  ExtFlash_RST_LOW ();
  __Ctrl(DELAYmS, 100);
  ExtFlash_RST_HIGH();
  
  
  GPIO_InitTypeDef    GPIO_InitStructure;
  //Before DFU 3.50, redefine the OUT_BZ pin attribute GPIO_PuPd_DOWN
  if((memcmp((u8*)__Info(DFU),"V3.51",5))<0){
    GPIO_InitStructure.GPIO_Pin   = GPIO_Pin_9; //OUT_BZ
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_InitStructure.GPIO_PuPd  = GPIO_PuPd_DOWN;
    GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_AF;
    GPIO_Init(GPIOC, &GPIO_InitStructure);
    GPIO_PinAFConfig(GPIOC, GPIO_PinSource9, GPIO_AF_2);//MAP_BZ            
  }
  
}
/*******************************************************************************
 DevCtrl:  hardware device control
*******************************************************************************/
void Ctrl(u8 Item, u32 Val)
{
  switch (Item){

    case PM_EN:   if(Val == ENABLE){
                    I2C_Write(PM_ID, DC1_LDO23, DC1_EN | LDO2_EN | LDO3_EN);
                    I2C_Write(PM_ID, PWR_ADEN, ADC_EN);
                    I2C_Write(PM_ID, QNT_REG,  QNT_EN);
                  }                                 break;
    case PM_VDC1: I2C_Write(PM_ID, DC1_VO,   Val);  break;
    case PM_LDO:  I2C_Write(PM_ID, LDO23_VO, Val);  break;
    case PM_CTRL: I2C_Write(PM_ID, PWR_CTRL, Val);  break; // FLASH1HZ, FLASH4HZ, CHG_ACT, PWR_OFF
    case TP_RST:  TP_RST_LOW();  Wait_mS(200);
                  TP_RST_HIGH(); Wait_mS(500);     break;
    default: break;
  }
}
/*******************************************************************************
  TouchPad IRQ Config
*******************************************************************************/
void TPIRQ_Config(void)
{
  EXTI_InitTypeDef   EXTI_InitStructure;
  NVIC_InitTypeDef   NVIC_InitStructure;

  Ctrl(TP_RST, 0);
  
  SYSCFG_EXTILineConfig(EXTI_PortSourceGPIOD, EXTI_PinSource8); // EXTI9_5 to PD8 pin 
  EXTI_InitStructure.EXTI_Line    = EXTI_Line8;
  EXTI_InitStructure.EXTI_Mode    = EXTI_Mode_Interrupt;
  EXTI_InitStructure.EXTI_Trigger = EXTI_Trigger_Falling;
  EXTI_InitStructure.EXTI_LineCmd = ENABLE;
  EXTI_Init(&EXTI_InitStructure);

  NVIC_InitStructure.NVIC_IRQChannel                   = EXTI9_5_IRQn;
  NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1;
  NVIC_InitStructure.NVIC_IRQChannelSubPriority        = 2;
  NVIC_InitStructure.NVIC_IRQChannelCmd                = ENABLE;
  NVIC_Init(&NVIC_InitStructure);
  EXTI_ClearITPendingBit(EXTI_Line8);
}  
/*******************************************************************************
 Info :  hardware device information
*******************************************************************************/
u32 Info(u8 Item) 
{ u8 Buf[6];
  switch (Item){
    case P_INFO:  I2C_Read(PM_ID, PM_INFO, Buf, 2);
                  return *(u16*)Buf;
    case P_VUSB:  I2C_Read(PM_ID, V_USB,   Buf, 2);
                  return 17*(Buf[1]|(Buf[0]<<4))/10;
    case P_IUSB:  I2C_Read(PM_ID, I_USB,   Buf, 2);
                  return 375*(Buf[1]+(Buf[0]<<4))/1000;
    case P_TEMP:  I2C_Read(PM_ID, _TEMP,   Buf, 2);
                  return (Buf[1]+(Buf[0]<<4))-1447;    
    case P_VBAT:  I2C_Read(PM_ID, V_BAT,   Buf, 2);
                  return 11*(Buf[1]+(Buf[0]<<4))/10;  
    case P_ICHG:  I2C_Read(PM_ID, I_CHG,   Buf, 2);
                  return (Buf[1]+(Buf[0]<<5))/2;      
    case P_IBAT:  I2C_Read(PM_ID, I_BAT,   Buf, 2);
                  return (Buf[1]+(Buf[0]<<5))/2;      
    case P_VAPS:  I2C_Read(PM_ID, V_APS,   Buf, 2);
                  return 14*(Buf[1]|(Buf[0]<<4))/10;  
    case P_QNT1:  I2C_Read(PM_ID, Q_CHG,  Buf, 4);
                  Rev32((u32*)Buf); return *(u32*)Buf;                        
    case P_QNT2:  I2C_Read(PM_ID, Q_CNT,  Buf, 4);
                  Rev32((u32*)Buf); return *(u32*)Buf;                            
    default:      return 0; 
  }
}  