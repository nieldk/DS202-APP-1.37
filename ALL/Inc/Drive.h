/********************* (C) COPYRIGHT 2014 e-Design Co.,Ltd. ********************
 Brief   : low level hardware configuration                                            Author : bure
*******************************************************************************/
#ifndef __DRIVE_H
#define __DRIVE_H

#include "STM32F30x.h"

//============================================================================//

extern vu32 CntSec;
extern u8   StateA, StateB, CouplA, CouplB, GainA, GainB, KindA, KindB, Twink;
extern u16  KeyIn, Vbat, Ichg;
extern s16  PopCnt, MenuCnt;
extern u8   Key_flag;
extern u8   StdBy_Flag;
extern u8   StdBy_Key;
#define DONE            0
#define BLINK           1
#define OFF             0
#define ON              1
#define WAIT_TIMES      100000

//=====+========+========+========+========+========+========+========+========+
//Item:|product model|hardware version| MCU model| LCD model| LCD model|FPGA model| DFU version| OEM version|
//-----+--------+--------+--------+--------+--------+--------+--------+--------+
// RET:|   u8*  |   u8*  |   u8*  |   u8*  |   u8*  |   u8*  |   u8*  |   u8*  |
//-----+--------+--------+--------+--------+--------+--------+--------+--------+
//enum   {  PROD,     SCH,     MCU,     LCD,     ADC,    FPGA,     DFU,     OEM,
//=====+========+========+========+========+========+========+========+========+


//----------------------------- key code define ------------------------------//
//#define K_PWR           0x01     /* power key */
//#define K_RUN           0x02     /* run/pause key */
#define K_OK            0x04     /* Bit2           */
#define K_UP            0x08     /* Bit3           U key*/
#define K_DOWN          0x10     /* Bit4           D key*/
#define K_LEFT          0x20     /* Bit5           L key*/
#define K_RIGHT         0x40     /* Bit6           R key*/
#define K_ACT           0x80     /* Bit7           A key*/
#define PWR_HOLD        0x0100   /*POWER long press*/
#define RUN_HOLD        0x0200   /*RUN long press*/
#define DOUBLE_K        0x0400   /*double click*/
#define HOLD_K          0x0800   /*long press*/
//----------------------------------------------------------------------------//
void USB_MSD_Config(void);
void Drive(u8 Device, u32 Value);
void SysTick_ISP(void);
void Ctp_ISP(void);
void Wait_mS(u16 mS);
void AiPosi(u8 Val);
void BiPosi(u8 Val);
void Beep(u16 mS);
void Delay_mS(vu32 mS);
void Keys_Detect(void);
void ADC_Start(void);
void __USB_Port(u8 NewState);
void TIM6_Config(void);
void TIM6_ISP(void);
#endif
/********************************* END OF FILE ********************************/
