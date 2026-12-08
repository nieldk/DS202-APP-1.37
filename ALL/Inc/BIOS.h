/********************* (C) COPYRIGHT 2014 e-Design Co.,Ltd. ********************
 Brief   : low level hardware configuration                                          Author : bure
*******************************************************************************/
#ifndef __BIOS_H
#define __BIOS_H

#include "STM32F30x.h"

extern u16 AutoPwr_Cnt,AutoPwr_Cnt,PwrCnt,PD_Cnt,RunCnt, BeepCnt;
extern u16 Key_Wait_Cnt,Key_Repeat_Cnt;
extern u8  NumStr[20];


enum{LOW = 0, HIGH = 1, ANALOG = 2, PULSED = 4, SIMULTANEO = 5, INTERLEAVE = 6,};


// definition of Item in the function u32 Info(u8 Item) and description of the return value type
//=====+========+========+========+========+========+========+========+========+
//Item:|product model|hardware version| MCU model| LCD model| LCD model|FPGA model| DFU version| OEM version|
//-----+--------+--------+--------+--------+--------+--------+--------+--------+
// RET:|   u8*  |   u8*  |   u8*  |   u8*  |   u8*  |   u8*  |   u8*  |   u8*  |
//-----+--------+--------+--------+--------+--------+--------+--------+--------+
enum   {  PROD,     SCH,     MCU,     LCD,     ADC,    FPGA,     DFU,     OEM,
//=====+========+========+========+========+========+========+========+========+
//Item:| disk capacity|sector size|sector count|product SN|license|power state|input voltage|input current|
//-----+--------+--------+--------+--------+--------+--------+--------+--------+
// RET:|   u8*  |   u16  |   u16  |   u32  |   u8   |   u16  | u16 mV | u16 mA |
//-----+--------+--------+--------+--------+--------+--------+--------+--------+
          DISK,   SECTOR,  AMOUNT,  DEV_SN,  LIC_OK,  P_INFO,  P_VUSB,  P_IUSB,
//=====+========+========+========+========+========+========+========+========+
//Item:|power temperature|battery voltage|charge current|discharge current|supply voltage|charge capacity|discharge capacity|sine table|
//-----+--------+--------+--------+--------+--------+--------+--------+--------+
// RET:|  u8 C  | u16 mV | u16 mA | u16 mA | u16 mV |   u32  |   u32  |   u16* |
//-----+--------+--------+--------+--------+--------+--------+--------+--------+
         P_TEMP,  P_VBAT,  P_ICHG,  P_IBAT,  P_VAPS,  P_QNT1,  P_QNT2, SIN_TAB, 
//=====+========+========+========+========+========+========+========+========+
//Item:|triangle table|sawtooth table|sample count|sample count|input keys|
//-----+--------+--------+--------+--------+--------+--------+--------+--------+
// RET:|   u16* |   u16* |   u16  |   u16  |   u8   |
//-----+--------+--------+--------+--------+--------+--------+--------+--------+
        TRG_TAB, SAW_TAB, CHA_CNT, CHB_CNT,  KEY_IN,};
//=====+========+========+========+========+========+========+========+========+

#define K_PWR             0x01     /* power switch key */
#define K_RUN             0x02     /* RUN key      */
#define K_DFU             K_PWR
#define DFU_KEY_ST()      PWR_KEY_ST()



// definition of Item in the function void Ctrl(u8 Item, u32 Val) and description of the Val type
//=====+========+========+========+========+========+========+========+========+
//Item:|system config| LCD clear| LCD orientation|ms delay|interrupt timer|buzzer state|buzzer volume|backlight brightness|
//-----+--------+--------+--------+--------+--------+--------+--------+--------+
// Val:|   u8   |  Color |   0~3  |   mS   |   mS   |   0/1  |  0~99  |  0~99  |
//-----+--------+--------+--------+--------+--------+--------+--------+--------+
enum   {SYS_CFG, LCD_CLR, LCD_DIR, DELAYmS, SYS_INT, BUZZ_ST, BUZZVOL, B_LIGHT,    
//=====+========+========+========+========+========+========+========+========+
//Item:|output mode|pulse divider|pulse period|pulse width|analog timing|analog points|analog data|analog level|
//-----+--------+--------+--------+--------+--------+--------+--------+--------+
// Val:|   0~2  |   u16  |   u16  |   u16  |  0~99  |   u16  |  u16*  |   u16  |
//-----+--------+--------+--------+--------+--------+--------+--------+--------+
        OUT_MOD, OUT_PSC, OUT_ARR, OUT_WTH, DAC_TIM, OUT_CNT, OUT_BUF, OUT_VAN, 
//=====+========+========+========+========+========+========+========+========+
//Item:|power enable| DC1 power| LDO power|power signal|sample state|sample timing|sample buffer|sample total|
//-----+--------+--------+--------+--------+--------+--------+--------+--------+
// Val:|   0~1  |   u8   |   u8   |   u8   |   0~1  |   u16  |  u16*  |   u16  |
//-----+--------+--------+--------+--------+--------+--------+--------+--------+
         PM_EN,   PM_VDC1, PM_LDO, PM_CTRL, SMPL_ST, SMPLTIM, SMPLBUF, SMPLNUM, 
//=====+========+========+========+========+========+========+========+========+
//Item:| CHA range| CHB range| CHA offset| CHA offset|touch reset|
//-----+--------+--------+--------+--------+--------+--------+--------+--------+
// Val:|   0~1  |   u8   | 0~4095 | 0~4095 |    0   | 
//-----+--------+--------+--------+--------+--------+--------+--------+--------+
        AiRANGE, BiRANGE, AOFFSET, BOFFSET,  TP_RST,};
//=====+========+========+========+========+========+========+========+========+


// description of the device types defined by Val in the function void Ctrl(SYS_CFG, Val)
//=====+=================+=================+=================+=================+
// Val:|   RCC init    |  Timers init  |   GPIO & OpAmp  |   TouchPad IRQ  |
//-----+-----------------+-----------------+-----------------+-----------------+
enum   {  RCC_DEV = 0x01,   TIM_DEV = 0x02,  GPIO_OPA = 0x04,   CTP_DEV = 0x08,
//-----+-----------------+-----------------+-----------------+-----------------+
//     |    I2C init   |  ADC DAC init |    LCD init   |    MSD init   |
//-----+-----------------+-----------------+-----------------+-----------------+
          I2C_SPI = 0x10,   ADC_DAC = 0x20,   LCD_DEV = 0x40,  USB_DISK = 0x80,};
//=====+=================+=================+=================+=================+


// description of the channel characteristics defined by Val in the function void Ctrl(AiRANGE/BiRANGE, AC+LV+ACT)
//======+======================+=======================+=======================+
// Val: |      AC/DC coupling      |     low/high voltage range     |     grounded/active state     |
//------+----------------------+-----------------------+-----------------------+
enum    { AC = 0x00, DC = 0x02,  LV = 0x00,  HV = 0x01, GND = 0x00, ACT = 0x04,};
//======+======================+=======================+=======================+

//------------------------------ SCI macros --------------------------------

#define SCI_CLK_HIGH()    GPIOA->BSRR = USB_DN
#define SCI_DIO_HIGH()    GPIOA->BSRR = USB_DP

#define SCI_CLK_LOW()     GPIOA->BRR  = USB_DN
#define SCI_DIO_LOW()     GPIOA->BRR  = USB_DP

#define SCI_DIO_ST        GPIOA->IDR & USB_DP

//--------------------------- Touch pad control macros -----------------------------

#define TP_RST_HIGH()     GPIOD->BSRR = RST_TP
#define TP_RST_LOW()      GPIOD->BRR  = RST_TP

//----------------------- Ext Flash control macros -----------------------------

#define ExtFlash_CS_HIGH()  GPIOD->BSRR = SPI_CS
#define ExtFlash_CS_LOW()   GPIOD->BRR  = SPI_CS
#define ExtFlash_RST_HIGH() GPIOD->BSRR = SPI_RST
#define ExtFlash_RST_LOW()  GPIOD->BRR  = SPI_RST


void Ctrl(u8 Device, u32 Value);
u32  __Info(u8 Item);
void __Ctrl(u8 Device, u32 Value);
void __ExtFlashSecWr(u8* pBuf, u32 WrAddr);
void __ExtFlashDataRd(u8* pBuf, u32 RdAddr, u16 Len);
u16  __I2C_Write(u8 DevID, u8 Addr, u8 Data);
u16  __I2C_Read (u8 DevID, u8 Addr, u8* pBuf, u16 n);
void __SetBlock(u16 x1, u16 y1, u16 x2, u16 y2);     // LCD Set Block
void __SetPosi(u16 x0, u16 y0);                      // LCD Set Posision
void __SetPixel(u16 Color);                          // LCD Set Pixel
void __SendPixels(u16* pBuf, u16 n);                 // LCD Send Pixels
u16  __ReadPixel(void);                              // LCD Read Pixel
u16  __Font_8x14(u8 Code, u16 Row);
void __Disp_Logo(u16 x0, u16 y0);
void __Disp_Str(u16 x, u16 y, u16 Color, u8 *s);
u8   __FLASH_Prog(u32 Addr, u16 Data);
void __FLASH_Erase(u32 Addr);
void __Disp_OEM(void);



#endif
/********************************* END OF FILE ********************************/
