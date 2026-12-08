/******************** (C) COPYRIGHT 2014 e-Design Co.,Ltd. *********************
 File Name : Process.c
 Version   : DS202 APP Ver 1.00                                    Author : bure
*******************************************************************************/
#include "Version.h"
#include "Process.h"
#include "Bios.h"
#include "Func.h"
#include "Draw.h"
#include "Menu.h"
#include "Drive.h"
#include "File.h"
#include "Math.h"

void __Mem32Fill(u32* pMem, u32 Data, u32 n);
void WaveLtdOut(u8* Buf, s16 Value);
void Analys(void);
void Align_Set(void);

u16  T0_PerCnt = PRE_SMPL;

//vertical channel coefficient table
//=======+======+======+======+======+======+======+======+======+======+======+
//       |          LV range steps             |          HV range steps             |
//-------+------+------+------+------+------+------+------+------+------+------+
// range  |   0  |   1  |   2  |   3  |   4  |   5  |   6  |   7  |   8  |   9  |
//-------+------+------+------+------+------+------+------+------+------+------+
// gain  |  x20 |  x10 |  x5  |  x2  |  x1  |  x20 |  x10 |  x4  | x2.5 |  x1  | 
//-------+------+------+------+------+------+------+------+------+------+------+
uc8 GK[]={    1,     2,     5,    10,    20,     1,     2,     4,    10,    20,}; 
//-------+------+------+------+------+------+------+------+------+------+------+

// horizontal channel coefficient table
//========+======+======+======+======+======+======+======+======+======+======+          
//uc8 TB[][5] = // time base strings /Div                                            |
//--------+------+------+------+------+------+------+------+------+------+------+
//        { "1uS", "2uS", "5uS","10uS","20uS","50uS",".1mS",".2mS",".5mS","1mS", 
//          "2mS", "5mS","10mS","20mS","50mS","0.1S","0.2S","0.5S","1.0S","2.0S"};
//--------+------+------+------+------+------+------+------+------+------+------+
// standard value    25M  12.5M     5M   2.5M  1.25M    .5M   .25M  .125M    50K    25K |
//         12.5K     5K   2.5K  1.25K    .5K   .25K  .125K   50Hz   25Hz   12.5 |
//--------+------+------+------+------+------+------+------+------+------+------+
// actual value  10.3M  10.3M  5.14M  2.57M  1.252M   .5M   .25M  .125M    50K    25K |
//         12.5K     5K   2.5K  1.25K    .5K   .25K  .125K   50Hz   25Hz   12.5 |
//--------+------+------+------+------+------+------+------+------+------+------+

uc16 PSC[] ={  2 ,   2 ,    2 ,    2 ,    4 ,   32 ,   32 ,   32 ,    32 ,   32 ,
              32 ,  64 ,  128 ,  128 ,   256,   512,   512,   512,   1024,  1024};
//----------+------+------+------+------+------+------+------+------+------+----+
uc16 ARR[] ={ 29 ,  29 ,   29 ,    29,   29 ,    9 ,   18 ,   36 ,    90 ,    180,
              360,  450,   450,   900,  1125,  1125,  2250,  5625,   5625,  11250};
//--------+------+------+------+------+------+------+------+------+------+------+
uc16 KS[]={  205,   410,   512,  1024,  1024,  1024,  1024,  1024,  1024,  1024, 
//uc16 KS[]={  256,   512,   512,  1024,  1024,  1024,  1024,  1024,  1024,  1024, 
//uc16 KS[]={ 128,  256,  512,  1024,  1024,  1024,  1024,  1024,  1024,  1024, 
/* interpolation */  1024,  1024,  1024,  1024,  1024,  1024,  1024,  1024,  1024,  1024,};
//========+======+======+======+======+======+======+======+======+======+======+

u8   Norm_Clr = 0, NORM_Kflag, SNGL_Kflag = 1;
u16  Smpl[0x4000];
u8*  V_Buf = VRAM_PTR; // display buffer VRAM = CCM = 0x10000000~0x10001FFF 8KB
s32  PmaxA, PmaxB, PminA, PminB, PavgA, PavgB,PrmsA, PrmsB,PvppA,PvppB,PmidA, PmidB;
u32  PssqA, PssqB;
u32  HighA, HighB, LowA,  LowB,  EdgeA, EdgeB;


 // vertical channel (zero/gain) correction coefficient table  LV = low voltage range,  HV = high voltage range   
 //=============+=======+=======+=======+=======+=======+=======+=======+=======+
 //  range steps   |   LV  |   HV  |   LV  |   HV  |   LV  |   HV  |   LV  |   HV  |
 //-------------+-------+-------+-------+-------+-------+-------+-------+-------+
 //             | CH_A zero offset | CH_B zero offset | CH_A gain factor | CH_B gain factor |
 //-------------+-------+-------+-------+-------+-------+-------+-------+-------+
s16   Kpg[] =    {  2044,   2046,   2011,   2046,   1240,   1240,   1240,   1240,}; 
sc16 Kpgc[] =    {  2005,   2053,   1983,   2058,   1254,   1261,   1254,   1256,};
//=============+=======+=======+=======+=======+=======+=======+=======+=======+
s16 *KpA = &Kpg[0], *KpB = &Kpg[2], *KgA = &Kpg[4], *KgB = &Kpg[6];
s16 Posi_3F1, Posi_3F2, Posi_3F3;
s16 Trigger_k;              //trigger or not: greater than 0 triggers, less than 0 does not
s16 Ch1_Posi, Ch2_Posi, Ch3_Posi, Tri_Posi;
/*******************************************************************************
 Align_Set:  error correction
*******************************************************************************/
void Align_Set(void)
{ 
  s16 i, TmpA = 0, TmpB = 0, StA = 0, StB = 0;
  
  Analys(); 
  for(i=0; i<400; i++){
    AiPosi(100);          BiPosi(100);       // set the reference point
    Wait_mS(10);                             // Wait 10mS
    Analys();                    
    TmpA = 2047-PavgA;    TmpB = 2047-PavgB;
    
    if(TmpA != 0) {
      KpA[KindA] += TmpA; StA = 0;           // CH_A error correction
    } else StA++; 
    
    if(TmpB != 0) {
      KpB[KindB] += TmpB; StB = 0;           // CH_B error correction
    } else StB++; 
    
    if((StA > 4)&&(StB > 4)) return;
  } 
}
/*******************************************************************************
 Channel's zero alignment:  align the channel vertical offset zero point
  u32  Bk = TmpB; // 8192~409
  __Ctrl(BOFFSET,(((u8)Val-100)*1024*GK[GainB+5*KindB])/KgB[KindB]+KpB[KindB]);
*******************************************************************************/
void Zero_Align(void)
{
  GainA  = GainB  = x20;      
  KindA  = KindB  = HV;
  __Ctrl(AiRANGE, HV+AC+GND); __Ctrl(BiRANGE, HV+AC+GND); // set the LV range input range
  AiPosi(100);                BiPosi(100);                // set the LV range reference zero point  
  Wait_mS(1000); 
  for(u8 i=0; i<100; i++) Analys(); 
  Align_Set();                      // correct the zero point error after the delay 
  
  KindA  = KindB  = LV;
  __Ctrl(AiRANGE, LV+AC+GND); __Ctrl(BiRANGE, LV+AC+GND); // set the HV range input range
  AiPosi(100);                BiPosi(100);                // set the HV range reference zero point 
  Wait_mS(1000); 
  Align_Set();                      // correct the zero point error after the delay
}
/*******************************************************************************
 Channel's error analys
*******************************************************************************/
void Analys(void)
{
  u32  i, SumA = 0, SumB = 0;

  __Ctrl(SMPL_ST, DISABLE); 
  __Ctrl(SMPLTIM, 360-1);           // 144MHz/360 = 400kHz = 2.5uS
  __Ctrl(SMPLNUM, 8192);  // 8192
  __Ctrl(SMPL_ST, ENABLE); 
  while((__Info(CHA_CNT) && __Info(CHB_CNT)) != 0) {};
  for(i=4000; i<8000; i++){
    SumA += Smpl[i];  
    SumB += Smpl[i+8192]; //8192
  }
  PavgA = SumA/4000; // 4000
  PavgB = SumB/4000; // 4000
}
/*******************************************************************************
 Channel's data process
*******************************************************************************/
void Process(void)
{
//------------------ Data preprocessing, build near pointers to speed up data access -----------------//
  u16 SmplCnt = 0;
  
  u8*  BufA = (u8*)(V_Buf+TR1_pBUF);
  u8*  BufB = (u8*)(V_Buf+TR2_pBUF); 
  u8*  BufC = (u8*)(V_Buf+TR3_pBUF);
  u16* Ain  = (u16*)&Smpl[0];
  u16* Bin  = (u16*)&Smpl[8192];                  //8192

  s32  Ak = (KgA[KindA]*4)/GK[GainA+5*KindA];
  s32  Bk = (KgB[KindB]*4)/GK[GainB+5*KindB];     // 8192~409
  s16  i = 0, n = 0, k = 0, p = 0;
  
  s16  VtlA = 0, ViA = 0, VthA = 0, VeA = 0, VpA = 0, VoA = 0;            // VtA, 
  s16  VtlB = 0, ViB = 0, VthB = 0, VeB = 0, VpB = 0, VoB = 0;            // VtB, 
  
  u16  DtA   = 0, TslA  =  0, TshA = 0, StA  = 2; 
  u16  DtB   = 0, TslB  =  0, TshB = 0, StB  = 2; 
  u16  FallA = 0, RiseA =  0, UpA  = 0, DnA  = 0;  
  u16  FallB = 0, RiseB =  0, UpB  = 0, DnB  = 0;  
  u32  MaxA  = 0, MinA  = ~0, SumA = 0, SsqA = 0; // maximum/minimum, sum/sum of squares = 0
  u32  MaxB  = 0, MinB  = ~0, SumB = 0, SsqB = 0;
  
  Posi_3F1 = PopMenu1_Value[CH3_Posi] - FileBuff[0];
  Posi_3F2 = PopMenu1_Value[CH3_Posi] - FileBuff[1]; 
  Posi_3F3 = PopMenu1_Value[CH3_Posi] - FileBuff[2];  
  
  u16  Dpth  = DEPTH[PopMenu1_Value[WIN_Depth]];//-1;// = 1024, 2048, 4096, 8192
  u16  Tp    = T0_PerCnt, Tm = PopMenu1_Value[TRI_Mode]&1;
  u16  Ks    = KS[PopMenu1_Value[TIM_Base]],  Sm = PopMenu1_Value[TRI_Sync];   
  u16  Ap    = ParamTab[P1x2]/2;
  u16  Bp    = ParamTab[P2x2]/2;
  u16  Cp    = ParamTab[P3x2]/2;
  u8   TrSrc = PopMenu1_Value[TRI_Ch] & 1;
     
//---------------------- Trigger condition preprocessing, build the actual trigger threshold ---------------------//
  if(Status == STOP){   
    VtlA  = (((Tri_Posi+Ch1_Posi-100-0)<<12)/Ak)+2048; 
    VthA  = (((Tri_Posi+Ch1_Posi-100+0)<<12)/Ak)+2048;
    VpA   = (((ParamTab[P1x2]/2       -100)<<12)/Ak)+2048;
    VtlB  = (((Tri_Posi+Ch2_Posi-100-0)<<12)/Bk)+2048; 
    VthB  = (((Tri_Posi+Ch2_Posi-100+0)<<12)/Bk)+2048;
    VpB   = (((ParamTab[P2x2]/2       -100)<<12)/Bk)+2048;
  }
  else{
    VtlA  = (((PopMenu1_Value[TRI_Ch1]+PopMenu1_Value[CH1_Posi]-100-0)<<12)/Ak)+2048; 
    VthA  = (((PopMenu1_Value[TRI_Ch1]+PopMenu1_Value[CH1_Posi]-100+0)<<12)/Ak)+2048;
    VpA   = (((ParamTab[P1x2]/2       -100)<<12)/Ak)+2048;
    VtlB  = (((PopMenu1_Value[TRI_Ch2]+PopMenu1_Value[CH2_Posi]-100-0)<<12)/Bk)+2048;
    VthB  = (((PopMenu1_Value[TRI_Ch2]+PopMenu1_Value[CH2_Posi]-100+0)<<12)/Bk)+2048;
    VpB   = (((ParamTab[P2x2]/2       -100)<<12)/Bk)+2048;
  }
//-------------------------- Sample data statistics and analysis ------------------------------//
  
  if(PopMenu1_Value[TIM_Base]>9) //>1ms
    SmplCnt = Dpth-DEPTH[PopMenu1_Value[WIN_Depth]]/2;
  else  
    SmplCnt = Dpth+1;
  
  if(((PopMenu1_Value[TRI_Sync] == NONE)||(PopMenu1_Value[TRI_Sync] == SCAN))
     &&(PopMenu1_Value[TIM_Base]>11)){
       Dpth = 300;
       PopMenu1_Value[WIN_Posi]= 0;
     }
  
  
  n = DMA_CH_A->CNDTR;  
  
  if(n < SmplCnt){
    
    for(i=0; i<Dpth; i++){
      n = DMA_CH_A->CNDTR;
      if(i >= (Dpth-n)) break;               // skip one period to wait for the A/D conversion to finish
      ViA = Ain[i]; ViB = Bin[i];        
      
      if(MaxA < ViA) MaxA = ViA;  if(MaxB < ViB) MaxB = ViB;  // maximum
      if(MinA > ViA) MinA = ViA;  if(MinB > ViB) MinB = ViB;  // minimum
      SumA += ViA;                SumB += ViB;                // sum
      SsqA +=(ViA-VpA)*(ViA-VpA); SsqB +=(ViB-VpB)*(ViB-VpB); // sum of squares
      
      if(StA == 2) DtA = 0;                  // discard the time accumulated before the first CH_A edge
      else         DtA++;
      if(StB == 2) DtB = 0;                  // discard the time accumulated before the first CH_B edge
      else         DtB++;
      if(ViA > VthA){                        // ViA above the upper threshold
        if(StA == 0){
          TslA += DtA; DtA = 0; RiseA++;     // CH_A low time accumulation, rising edge accumulation
          if(UpA < Tp) UpA = i;              // record the position of the first CH_A rising edge after pre-sampling
        }  
        StA = 1;                             // set the current CH_A state to high
      } else if(ViA < VtlA){                 // ViA below the lower threshold
        if(StA == 1){
          TshA += DtA; DtA = 0; FallA++;     // CH_A high time accumulation, falling edge accumulation
          if(DnA < Tp) DnA = i;              // record the position of the first CH_A falling edge after pre-sampling
        }
        StA = 0;                             // set the current CH_A state to low
      }
      if(ViB > VthB){                        // ViB above the upper threshold
        if(StB == 0){
          TslB += DtB; DtB = 0; RiseB++;     // CH_B low time accumulation, rising edge accumulation
          if(UpB < Tp) UpB = i;              // record the position of the first CH_B rising edge after pre-sampling
        }
        StB = 1;                             // set the current CH_B state to high
      } else if(ViB < VtlB){                 // ViB below the lower threshold
        if(StB == 1){
          TshB += DtB; DtB = 0; FallB++;     // CH_B high time accumulation, falling edge accumulation
          if(DnB < Tp) DnB = i;              // record the position of the first CH_B falling edge after pre-sampling
        }
        StB = 0;                             // set the current CH_B state to low
      }
    }
  }
  if(n == 0){                              // output the measurements after all sampling is complete i == Dpth
    PmaxA = MaxA; PminA = MinA; PavgA = SumA/i; PssqA = SsqA/(i+1); 
    PmaxB = MaxB; PminB = MinB; PavgB = SumB/i; PssqB = SsqB/(i+1); 
    PrmsA = (Sqrt32(PssqA)); PmidA = (PmaxA + PminA)/2; PvppA = PmaxA - PminA;
    PrmsB = (Sqrt32(PssqB)); PmidB = (PmaxB + PminB)/2; PvppB = PmaxB - PminB;
    
    HighA = TshA/FallA; LowA = TslA/RiseA; EdgeA = FallA+ RiseA;
    HighB = TshB/FallB; LowB = TslB/RiseB; EdgeB = FallB+ RiseB;
  }
//--------------------------- Generate waveform display data -------------------------------//
 /* 
  if((Sm != NONE)&&(Sm != SCAN)){
    if(TrSrc == CH_A) k =((Tm == RISE)? UpA : DnA)-Tp; // k: trigger edge position after pre-sampling 
    else              k =((Tm == RISE)? UpB : DnB)-Tp;
  } else              k = 1;                         // Force trigger in NONE and SCAN modes
  
*/
  
  if(((Sm == NONE)||(Sm == SCAN))){
    if(PopMenu1_Value[TIM_Base] > 11)
      k = 1;                         // Force trigger in NONE and SCAN modes
    else
    {
      if(TrSrc == CH_A) k =((Tm == RISE)? UpA : DnA)-Tp; // k: trigger edge position after pre-sampling 
      else              k =((Tm == RISE)? UpB : DnB)-Tp;
      if((Sm == SCAN)&&(k < 0)){ // In AUTO mode with no trigger
        if(i > Dpth/4) k = 1;    // force a trigger once the sample area is 1/4 full
        else           k = 0;    // do not display until the sample area is 1/4 full
      }
    }
  } 
  else   
  {
    if(TrSrc == CH_A) k =((Tm == RISE)? UpA : DnA)-Tp; // k: trigger edge position after pre-sampling 
    else              k =((Tm == RISE)? UpB : DnB)-Tp;
  }
  
  if((!n)&&(Sm == SNGL)&&(k > 0)){ // In SNGL mode with a trigger, stop automatically once the sample area is full
    Status = STOP; 
    Update_Status();
  }

  if((Sm == AUTO)&&(k < 0)){ // In AUTO mode with no trigger
    if(i > Dpth/4) k = 1;    // force a trigger once the sample area is 1/4 full
    else           k = 0;    // do not display until the sample area is 1/4 full
  }
  
  Trigger_k = k;
  
  if(Trigger_k>0)NORM_Kflag = 1;

  if((SNGL_Kflag)&&(Status == STOP)){
    Ch1_Posi = PopMenu1_Value[CH1_Posi];
    Ch2_Posi = PopMenu1_Value[CH2_Posi];
    Ch3_Posi = PopMenu1_Value[CH3_Posi];
    Tri_Posi = (PopMenu1_Value[TRI_Ch])?PopMenu1_Value[TRI_Ch2]:PopMenu1_Value[TRI_Ch1];
    SNGL_Kflag = 0;
  }
  
  if(k > 0){                                               // display handling when there is a trigger
    k += PopMenu1_Value[WIN_Posi]+((1024-Ks)*Tp+512)/1024; // waveform interpolation start point
    VeA =(((Ain[k]-2048)*Ak)>>12)+100; 
    VeB =(((Bin[k]-2048)*Bk)>>12)+100;
    
    if(k<8192-300){
      for(n=0; n<300;){
        ViA =(((Ain[k]-2048)*Ak)>>12)+100;
        ViB =(((Bin[k]-2048)*Bk)>>12)+100;
        k++;
        while(p > 0){
          VoA = VeA +((ViA-VeA)*(1024-p))/1024; // compute the interpolation of the current waveform point of channel A
          VoB = VeB +((ViB-VeB)*(1024-p))/1024; // compute the interpolation of the current waveform point of channel B
          
          if(Status == STOP){
            WaveLtdOut(BufA+n, VoA+(PopMenu1_Value[CH1_Posi]-Ch1_Posi));
            WaveLtdOut(BufB+n, VoB+(PopMenu1_Value[CH2_Posi]-Ch2_Posi));
            switch(PopMenu1_Value[CH3_Type]){                      
            case aNEG: WaveLtdOut(BufC+n, Ap-VoA+Cp);        break; // - CH_A
            case bNEG: WaveLtdOut(BufC+n, Bp-VoB+Cp);        break; // - CH_B
            case ADD:  WaveLtdOut(BufC+n, VoA-Ch1_Posi+VoB-Ch2_Posi+Cp); break; 
            //case SUB:  WaveLtdOut(BufC+n, Ch1_Posi-VoA-Ch2_Posi+VoB+Cp); break; 
            case SUB:  WaveLtdOut(BufC+n, (VoA-Ch1_Posi)-(VoB-Ch2_Posi)+Cp); break;
            case MR1:  WaveLtdOut(BufC+n, FileBuff[DAT_Var+n]     + Posi_3F1); break; 
            case MR2:  WaveLtdOut(BufC+n, FileBuff[DAT_Var+300+n] + Posi_3F2); break; 
            case MR3:  WaveLtdOut(BufC+n, FileBuff[DAT_Var+600+n] + Posi_3F3); break; 
            }
          }
          else{
            WaveLtdOut(BufA+n, VoA);
            WaveLtdOut(BufB+n, VoB);
            switch(PopMenu1_Value[CH3_Type]){                       
            case aNEG: WaveLtdOut(BufC+n, Ap-VoA+Cp);        break; // - CH_A
            case bNEG: WaveLtdOut(BufC+n, Bp-VoB+Cp);        break; // - CH_B
            case ADD:  WaveLtdOut(BufC+n, VoA-Ap+VoB-Bp+Cp); break; // CH_A+CH_B
            //case SUB:  WaveLtdOut(BufC+n, Ap-VoA-Bp+VoB+Cp); break; // CH_A-CH_B
            case SUB:  WaveLtdOut(BufC+n, (VoA-Ap)-(VoB-Bp)+Cp); break; // CH_A-CH_B
            case MR1:  WaveLtdOut(BufC+n, FileBuff[DAT_Var+n]     + Posi_3F1); break;
            case MR2:  WaveLtdOut(BufC+n, FileBuff[DAT_Var+300+n] + Posi_3F2); break; 
            case MR3:  WaveLtdOut(BufC+n, FileBuff[DAT_Var+600+n] + Posi_3F3); break; 
            }
          } 
          
          if(n++ >= 300) break;
          p -= Ks;
        }
        p += 1024;
        VeA = ViA; VeB = ViB;                                // temporarily store the value of the current waveform point
      }
    }
    Norm_Clr = 0;                                          //NORM clear screen
  } 
  else if((k < 0) && ((Sm != NORM)||(Norm_Clr))){          //NORM does not update the screen   
    for(n=0; n<300;){
      while(p > 0){
        WaveLtdOut(BufA+n, ~0);                            // trace A blanking
        WaveLtdOut(BufB+n, ~0);                            // trace B blanking
        switch(PopMenu1_Value[CH3_Type]){                  // trace C signal source  
          case MR1:  WaveLtdOut(BufC+n, FileBuff[DAT_Var+n]     + Posi_3F1);  break; 
          case MR2:  WaveLtdOut(BufC+n, FileBuff[DAT_Var+300+n] + Posi_3F2);  break; 
          case MR3:  WaveLtdOut(BufC+n, FileBuff[DAT_Var+600+n] + Posi_3F3);  break; 
          default:   WaveLtdOut(BufC+n, ~0);               // trace C blanking 
        }
        if(n++ >= 300) break;
        p -= Ks;
      }
      p += 1024;
    }
  }
  if((i == Dpth)&&(Status != STOP)) ADC_Start();       // restart ADC scan sampling
}
/*******************************************************************************
 WaveLimitd: waveform limited output
*******************************************************************************/
void WaveLtdOut(u8* Buf, s16 Value)
{
  asm(" MOVS    R2, #1     ");
  asm(" MOVS    R3, #199   ");
  asm(" CMP     R1, R2");
  asm(" ITT     MI         ");
  asm(" STRHMI  R2, [R0]   ");
  asm(" BXMI    LR         ");
  asm(" CMP     R1,  R3    ");
  asm(" ITE     LS         ");
  asm(" STRHLS  R1, [R0]   ");
  asm(" STRHHI  R3, [R0]   ");
}

/*******************************************************************************
 Set_Base: horizontal scan time base conversion setting
*******************************************************************************/
void Set_Base(u8 Base)
{
  TIM_AD->PSC = PSC[Base]-1;
  TIM_AD->ARR = ARR[Base]-1;
  TIM_AD->CCR3= (TIM_AD->ARR+1)/2;
}
/*******************************************************************************
 Auto_Fit: 
*******************************************************************************/

void Auto_Fit(void)
{
  u8 i,j,k=0;
  s16 Tmp,Tmp1,Tmp2;
  
  if(Status != STOP){
    //======Voltage range auto select==============
    for(i=0;i<9;i++){  
      //******channel A***********
      Tmp1 = ((((PmaxA-2048)*((KgA[KindA]*4)/GK[GainA+5*KindA]))>>12)+100-PopMenu1_Value[CH1_Posi]) 
           - ((((PminA-2048)*((KgA[KindA]*4)/GK[GainA+5*KindA]))>>12)+100-PopMenu1_Value[CH1_Posi]);
      if((Tmp1 < 40)&&(PopMenu1_Value[CH1_Vol] > 2)){       //40
        PopMenu1_Value[CH1_Vol]--;
        PopMenu1_Value[CH1_Posi]=100;
        Process();
        Update_Proc_All();
        Show_Title(); 
      } 
      else if((Tmp1 > 110)&&(PopMenu1_Value[CH1_Vol] < 9)){ //110
        PopMenu1_Value[CH1_Vol]++;
        PopMenu1_Value[CH1_Posi]=100;
        Process();
        Update_Proc_All();
        Show_Title(); 
      }
      //******channel B***********
      Tmp2 = ((((PmaxB-2048)*((KgB[KindB]*4)/GK[GainB+5*KindB]))>>12)+100-PopMenu1_Value[CH2_Posi]) 
           - ((((PminB-2048)*((KgB[KindB]*4)/GK[GainB+5*KindB]))>>12)+100-PopMenu1_Value[CH2_Posi]);
      if((Tmp2 < 40)&&(PopMenu1_Value[CH2_Vol] > 2)){
        PopMenu1_Value[CH2_Vol]--;
        PopMenu1_Value[CH2_Posi]=80;
        Process();
        Update_Proc_All();
        Show_Title();  
      }
      else if((Tmp2 > 110)&&(PopMenu1_Value[CH2_Vol] < 9)){
        PopMenu1_Value[CH2_Vol]++;
        PopMenu1_Value[CH2_Posi]=80;
        Process();
        Update_Proc_All();
        Show_Title();  
      } 
    }
    
    //============Identify the trigger source======================
    Process();
    __Ctrl(DELAYmS,100);
    Tmp1 = ((((PmaxA-2048)*((KgA[KindA]*4)/GK[GainA+5*KindA]))>>12)+100-PopMenu1_Value[CH1_Posi]) 
      - ((((PminA-2048)*((KgA[KindA]*4)/GK[GainA+5*KindA]))>>12)+100-PopMenu1_Value[CH1_Posi]);
    Tmp2 = ((((PmaxB-2048)*((KgB[KindB]*4)/GK[GainB+5*KindB]))>>12)+100-PopMenu1_Value[CH2_Posi]) 
      - ((((PminB-2048)*((KgB[KindB]*4)/GK[GainB+5*KindB]))>>12)+100-PopMenu1_Value[CH2_Posi]);
    
    if(Tmp1 > 20)
      PopMenu1_Value[TRI_Ch]=0;
    else if(Tmp2 > 20)
      PopMenu1_Value[TRI_Ch]=1;
    else 
      PopMenu1_Value[TRI_Ch]=0;
    
    Process();
    Update_Proc_All();
    Show_Title(); 
    __Ctrl(DELAYmS,100);
    
    //======Trigger line auto select==============
    if(!PopMenu1_Value[TRI_Ch]){//******channel A***********
      Tmp = (((((PmaxA-2048)*((KgA[KindA]*4)/GK[GainA+5*KindA]))>>12)+100-PopMenu1_Value[CH1_Posi]) 
             - ((((PminA-2048)*((KgA[KindA]*4)/GK[GainA+5*KindA]))>>12)+100-PopMenu1_Value[CH1_Posi]))/4;
      if((PopMenu1_Value[TRI_Ch1] > (((((PmidA-2048)*((KgA[KindA]*4)/GK[GainA+5*KindA]))>>12)+100-PopMenu1_Value[CH1_Posi])  + Tmp))||
         (PopMenu1_Value[TRI_Ch1] < (((((PmidA-2048)*((KgA[KindA]*4)/GK[GainA+5*KindA]))>>12)+100-PopMenu1_Value[CH1_Posi])  - Tmp))){
           if(fabs(((((PmidA-2048)*((KgA[KindA]*4)/GK[GainA+5*KindA]))>>12)+100-PopMenu1_Value[CH1_Posi])+15)<195)           
             PopMenu1_Value[TRI_Ch1] = ((((PmidA-2048)*((KgA[KindA]*4)/GK[GainA+5*KindA]))>>12)+100-PopMenu1_Value[CH1_Posi])+15 ;
           Process();
           Show_Title(); 
         }
      ParamTab[VTx2]= ParamTab[P1x2] + 2*PopMenu1_Value[TRI_Ch1];
      Update[VTF]|=UPD;
      Update_Label();
    }
    else{                       //******channel B***********
      Tmp = (((((PmaxB-2048)*((KgB[KindB]*4)/GK[GainB+5*KindB]))>>12)+100-PopMenu1_Value[CH2_Posi]) 
          - ((((PminB-2048)*((KgB[KindB]*4)/GK[GainB+5*KindB]))>>12)+100-PopMenu1_Value[CH2_Posi]))/4;
      if((PopMenu1_Value[TRI_Ch2] > (((((PmidB-2048)*((KgB[KindB]*4)/GK[GainB+5*KindB]))>>12)+100-PopMenu1_Value[CH2_Posi])  + Tmp))||
         (PopMenu1_Value[TRI_Ch2] < (((((PmidB-2048)*((KgB[KindB]*4)/GK[GainB+5*KindB]))>>12)+100-PopMenu1_Value[CH2_Posi])  - Tmp))){
           if(fabs(((((PmidB-2048)*((KgB[KindB]*4)/GK[GainB+5*KindB]))>>12)+100-PopMenu1_Value[CH2_Posi])+15)<195)
           PopMenu1_Value[TRI_Ch2] = ((((PmidB-2048)*((KgB[KindB]*4)/GK[GainB+5*KindB]))>>12)+100-PopMenu1_Value[CH2_Posi])+15 ;
           Process();
           Show_Title(); 
         }
      ParamTab[VTx2]= ParamTab[P2x2] + 2*PopMenu1_Value[TRI_Ch2];
      Update[VTF]|=UPD;
      Update_Label();
    }
    
    //===========Adjust the amplitude on level==================
    __Ctrl(DELAYmS,100);
    
    if(((((PmidB-2048)*((KgB[KindB]*4)/GK[GainB+5*KindB]))>>12)+100-PopMenu1_Value[CH2_Posi])>10){
      PopMenu1_Value[TRI_Ch]=1;
      Process();
      Update_Proc_All();
      Show_Title(); 
      __Ctrl(DELAYmS,100);
      for(i=0;i<9;i++){
        Process();
        Tmp2 = (((PmaxB-2048)*((KgB[KindB]*4)/GK[GainB+5*KindB]))>>12)+100-PopMenu1_Value[CH2_Posi];
        if((Tmp2 < 40)&&(PopMenu1_Value[CH2_Vol] > 2)){       //40
          PopMenu1_Value[CH2_Vol]--;
          PopMenu1_Value[CH2_Posi]=80;
          Process();
          Update_Proc_All();
          Show_Title(); 
        } 
        else if((Tmp2 > 100)&&(PopMenu1_Value[CH2_Vol] < 9)){ //110
          PopMenu1_Value[CH2_Vol]++;
          PopMenu1_Value[CH2_Posi]=80;
          Process();
          Update_Proc_All();
          Show_Title(); 
        }
      }
    }
    else if((((((PmaxB-2048)*((KgB[KindB]*4)/GK[GainB+5*KindB]))>>12)+100-PopMenu1_Value[CH2_Posi]) 
         - ((((PminB-2048)*((KgB[KindB]*4)/GK[GainB+5*KindB]))>>12)+100-PopMenu1_Value[CH2_Posi])) <10){
           //===========With no signal, set the voltage to 2V==================
        PopMenu1_Value[CH2_Vol]=7; //2v
        Process();
        Update_Proc_All();
        Show_Title();
        Show_Title(); 
        __Ctrl(DELAYmS,50);
      }
    
        if(((((PmidA-2048)*((KgA[KindA]*4)/GK[GainA+5*KindA]))>>12)+100-PopMenu1_Value[CH1_Posi])>10){
      PopMenu1_Value[TRI_Ch]=0;
      Process();
      Update_Proc_All();
      Show_Title(); 
      __Ctrl(DELAYmS,100);
      for(i=0;i<9;i++){
        Process();
        Tmp1 = (((PmaxA-2048)*((KgA[KindA]*4)/GK[GainA+5*KindA]))>>12)+100-PopMenu1_Value[CH1_Posi];
        if((Tmp1 < 40)&&(PopMenu1_Value[CH1_Vol] > 2)){       //40
          PopMenu1_Value[CH1_Vol]--;
          PopMenu1_Value[CH1_Posi]=100;
          Process();
          Update_Proc_All();
          Show_Title(); 
        } 
        else if((Tmp1 > 100)&&(PopMenu1_Value[CH1_Vol] < 9)){ //110
          PopMenu1_Value[CH1_Vol]++;
          PopMenu1_Value[CH1_Posi]=100;
          Process();
          Update_Proc_All();
          Show_Title(); 
        }
      }
    }
    else if((((((PmaxA-2048)*((KgA[KindA]*4)/GK[GainA+5*KindA]))>>12)+100-PopMenu1_Value[CH1_Posi]) 
         - ((((PminA-2048)*((KgA[KindA]*4)/GK[GainA+5*KindA]))>>12)+100-PopMenu1_Value[CH1_Posi])) <10){
      //===========With no signal, set the voltage to 2V==================
        PopMenu1_Value[CH1_Vol]=7; //2v
        Process();
        Update_Proc_All();
        Show_Title(); 
        __Ctrl(DELAYmS,50);
      }
    
    //======Time base auto select==============
        
    if(!PopMenu1_Value[TRI_Ch]){//******channel A***********
      Tmp1 = ((((PmaxA-2048)*((KgA[KindA]*4)/GK[GainA+5*KindA]))>>12)+100-PopMenu1_Value[CH1_Posi]) 
           - ((((PminA-2048)*((KgA[KindA]*4)/GK[GainA+5*KindA]))>>12)+100-PopMenu1_Value[CH1_Posi]);
      for(j=0;j<11;j++){
        Process();
        if((k==0)&&(EdgeA < 60)&&(PopMenu1_Value[TIM_Base] >5)){
          Set_Base(3);                           // hardware: set the scan time base range
          PopMenu1_Value[TIM_Base] = 3;
          Process();
          Show_Title(); 
          k=1;
        }
        if((EdgeA > 180)&&(PopMenu1_Value[TIM_Base] > 1)){
          PopMenu1_Value[TIM_Base]--;
          Set_Base(PopMenu1_Value[TIM_Base]);   // hardware: set the scan time base range
          //Process();
          Show_Title(); 
          __Ctrl(DELAYmS,50);
        }
        else if((EdgeA < 80)&&(PopMenu1_Value[TIM_Base] < 11)){
          PopMenu1_Value[TIM_Base]++;
          Set_Base(PopMenu1_Value[TIM_Base]);   // hardware: set the scan time base range
          //Process();
          Show_Title(); 
          __Ctrl(DELAYmS,50);
        }        
      }
      if(Tmp1 < 20){
        PopMenu1_Value[TIM_Base]=5; //50us
        Set_Base(PopMenu1_Value[TIM_Base]);   // hardware: set the scan time base range
        Show_Title(); 
        __Ctrl(DELAYmS,50);
      }
    }
    else{                       //******channel B***********
      Tmp2 = ((((PmaxB-2048)*((KgB[KindB]*4)/GK[GainB+5*KindB]))>>12)+100-PopMenu1_Value[CH2_Posi]) 
           - ((((PminB-2048)*((KgB[KindB]*4)/GK[GainB+5*KindB]))>>12)+100-PopMenu1_Value[CH2_Posi]);
      for(j=0;j<11;j++){
        Process();
        if((k==0)&&(EdgeB < 60)&&(PopMenu1_Value[TIM_Base] >5)){
          Set_Base(3);   
          PopMenu1_Value[TIM_Base] = 3;
          Process();
          Show_Title(); 
          k=1;
        }
        if((EdgeB > 180)&&(PopMenu1_Value[TIM_Base] > 1)){
          PopMenu1_Value[TIM_Base]--;
          Set_Base(PopMenu1_Value[TIM_Base]);   // hardware: set the scan time base range
          //Process();
          Show_Title(); 
          __Ctrl(DELAYmS,50);
        }
        else if((EdgeB < 80)&&(PopMenu1_Value[TIM_Base] < 11)){
          PopMenu1_Value[TIM_Base]++;
          Set_Base(PopMenu1_Value[TIM_Base]);   // hardware: set the scan time base range
          //Process();
          Show_Title(); 
          __Ctrl(DELAYmS,50);
        } 
      }
      if(Tmp2 < 20){
        PopMenu1_Value[TIM_Base]=5; //50us
        Set_Base(PopMenu1_Value[TIM_Base]);   // hardware: set the scan time base range
        Show_Title(); 
        __Ctrl(DELAYmS,50);
      }
    } 
  }
}


/******************************** END OF FILE *********************************/
