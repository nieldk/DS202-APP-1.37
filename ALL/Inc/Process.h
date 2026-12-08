/******************** (C) COPYRIGHT 2014 e-Design Co.,Ltd. *********************
 File Name : Process.h
 Version   : DS202 Ver 1.0                                         Author : bure
*******************************************************************************/
#ifndef __PROEESS_H
#define __PROEESS_H

#include "STM32F30x.h"
#define   PRE_SMPL    125

//==========+==========+==========+==========+==========+==========+==========+
// current state | sample depth | output mode | output range | output pulse width | file number | measurement 1  |
//----------+----------+----------+----------+----------+----------+----------+
enum        {   DPTH,      OUTM,      OUTF,      OUTW,     F_NUM,      VAL1,   
//----------+----------+----------+----------+----------+----------+----------+
//          | measurement 2  | window position | pre-sample value | current title | current label | edit selection | 
//----------+----------+----------+----------+----------+----------+----------+
                 VAL2,      VIEW,     PERS,      TITEL,     LABLE,     SELET,   
//----------+----------+----------+----------+----------+----------+----------+
//          | sync state |      battery voltage       |      working current       |
//----------+----------+----------+----------+----------+----------+----------+
                HOLD,  };//     VBAT,     VBAT_,     IBAT,     IBAT_,  
//==========+==========+==========+==========+==========+==========+==========+
  
//==========+==========+==========+==========+==========+==========+==========+
// SYNC option | auto trigger | normal trigger | single trigger | scan trigger | random trigger | pause mode |
//----------+----------+----------+----------+----------+----------+----------+
enum        {   AUTO,      NORM,      SNGL,      SCAN,      NONE,  };
//==========+==========+==========+==========+==========+==========+==========+

//==========+==========+==========+==========+==========+==========+==========+
// TRIG option | rising trigger | falling trigger | greater-than trigger | less-than trigger | narrower trigger | wider trigger |
//----------+----------+----------+----------+----------+----------+----------+
enum        {   RISE,      FALL,       G_T,       L_T,      THIN,      WIDE,  };
//==========+==========+==========+==========+==========+==========+==========+

//==========+==========+==========+==========+==========+==========+==========+
// OUTM option | analog output | pulse output |          |          |          |          |
//----------+----------+----------+----------+----------+----------+----------+
enum        {   ANLOG,     PULSE,                                             };
//==========+==========+==========+==========+==========+==========+==========+

//==========+==========+==========+==========+==========+==========+==========+
// XiGN option |  gain=20 |  gain=10 |  gain=5  |  gain=2  |  gain=1  |          |         
//----------+----------+----------+----------+----------+----------+----------+
enum        {    x20,       x10,        x5,        x2,        x1,             };
//==========+==========+==========+==========+==========+==========+==========+

//==========+==========+==========+==========+==========+==========+==========+
// VALx option | Ai RMS | Ai peak-to-peak | Ai maximum | Ai minimum | Ai average | Ai middle |
//----------+----------+----------+----------+----------+----------+----------+
enum        {   aRMS,      aP_P,      aMIN,      aMAX,      aAVG,      aMID, 
//----------+----------+----------+----------+----------+----------+----------+
//          | Bi RMS | Bi peak-to-peak | Bi maximum | Bi minimum | Bi average | Bi middle |
//----------+----------+----------+----------+----------+----------+----------+
                bRMS,      bP_P,      bMIN,      bMAX,      bAVG,      bMID, 
//----------+----------+----------+----------+----------+----------+----------+
//          |  voltage difference  |  time difference  |  frequency  |           |
//----------+----------+----------+----------+----------+----------+----------+
                V1_2,      T1_2,      TWTH,             };
//==========+==========+==========+==========+==========+==========+==========+


extern u8   Norm_Clr, SNGL_Kflag;
extern u16  Smpl[];
extern uc8  GK[];
extern s16  *KpA, *KpB, *KgA, *KgB, Kpg[];
extern u8   Fit_TB;;
extern s32  PmaxA, PmaxB, PminA, PminB, PavgA, PavgB,PrmsA, PrmsB,PvppA,PvppB,PmidA, PmidB;
extern u32  HighA, HighB, LowA,  LowB,  EdgeA, EdgeB,PssqA, PssqB;
extern u8*  V_Buf;
extern u16  T0_PerCnt;
extern u8   FitWait_Cnt ;
extern s16  Trigger_k ,Ch1_Posi, Ch2_Posi,Ch3_Posi, Tri_Posi;

void Process(void);
void Zero_Align(void);
void Slope_Align(u8 Item);
void Set_Base(u8 Base);
void Auto_Fit(void);
void Fit(void);

#endif /*__PROEESS_H*/
/******************************** END OF FILE *********************************/
