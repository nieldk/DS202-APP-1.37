/********************* (C) COPYRIGHT 2014 e-Design Co.,Ltd. ********************
File Name : main.c
Version   : DS202 Ver 1.0                                          Author : bure
*******************************************************************************/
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
#include "I2C.h"

/*******************************************************************************
V 1.29
  1.修改通道图标为“A”，“B”,增加10x14字体 
  2.增加了X10选项，V1-V2插着和测量值自动转换 
  3.格式规整 
  4.Save_Kpg保存参数个数增加到20，Save_Kpg()，校准时，Param重置
  5.X_Window 水平窗口
  6.增加svg保存文件 ，当存储深度为8K是，修复保存完后Pop打开问题 
  7.File保存文件时，全部累加Save_One_Param() 
  8.优化Auto_Fit的自动触发线设置；
  9.程序优化选择速度和大小兼顾优化
  10.优化选择Mid模式
  11.修改开机显示版本信息;
  12.增加__Disp_OEM，并判断OEM显示相应图标;
  13.优化选择High-balance模式
  14.优化CSV格式文件，0x00改0x20（空格）
  15.增加Show_Item_One();
  16.DAT文件保存Vol，Coupl，Probe,TRI_Mode,LOAD_DAT时回复保存时环境
  17.DAT文件ok
  18.BUF,CSV文件增加X10
  19.优化Auto_Fit

  1.29Beta0326
  改用模拟I2C
  待机恢复背光bug
  1.电源键短按和长按
  2.待机触摸不唤起(StdBy_Flag)
  3.电源短按待机(StdBy_Key)  

  APP V1.30
  保留DFU_OEM界面进入APP，只更新版本号信息
  Beep不响是时钟信号为低（关闭输出）

  APP V1.32
  OUT_BZ引脚一直至高，耗电情况  
  DFU3.50之前的版本，OUT_BZ引脚重新定义属性SPI_Config()
  在隐藏菜单时，能呼出关机界面
  Option.h中选择APP1，或APP2
  File.c中增加APP2保存参数设置，不与APP1同用
  文件名重改
  APP V1.33
  修改Channel C的A-B反向问题

APP V1.34:
  1.完善时基5us以下波形显示精度：KS[];
  2.优化ADC；
  3.完善Page3中的Product子选项的滑动问题；
  4.增加Pop子窗口自动关闭时间：POP_TIME
APP V1.35:
  1.增加File窗口快捷方式开关
APP V1.36:
  1.SCAN 模式  
  2.修改8K末端数据抖动
 
APP V1.37: 
  1.修复1ms以后，存储深度为存满就读取数据导致波形抖动问题
  2.增加SmplCnt判断采满1/2之后再读取

*******************************************************************************/

typedef void (*pFunc)(void);
void MSD_Disk_Config(void);
void Set_Licence(u16 x, u16 y);

//===============================APP版本号======================================
u8  APP_VERSION[] = "V1.37";   //不得超过12个字符

u8  Key_Flag    = 0; 
u8  CalPop_Flag = 1, ResPop_Flag = 1; 
u8  Menu_Temp[5], NumStr[20];
u16 FileInfo,     Label_Cnt;

void main(void)
{
  //===============================系统初始化===================================
  __Ctrl(SYS_CFG, RCC_DEV | TIM_DEV | GPIO_OPA | ADC_DAC  );
  SPI_Config();
#if   defined (APP1)  
  NVIC_SetVectorTable(NVIC_VectTab_FLASH, 0x8000);      //第一分区APP
#elif defined (APP2)  
  NVIC_SetVectorTable(NVIC_VectTab_FLASH, 0x20000);     //第二分区APP
#endif  
  SysTick_Config(SystemCoreClock/1000);                 //SysTick = 1mS
  __Ctrl(B_LIGHT, 50);                                  //打开 LCD 背光照明 50%
  Ctrl(PM_CTRL, CHG_ACT);                               //充电模式 LED长亮
  __Ctrl(BUZZVOL, 50);                                  //设定蜂鸣器音量(0~100%) 
  Beep(200);                                            //200mS                                     
  USB_MSD_Config();
  Init_Fat_Value();
  TIM6_Config(); 
  __Ctrl(SMPL_ST, DISABLE);
  __Ctrl(SMPL_ST, SIMULTANEO);
  __Ctrl(SMPLBUF, (u32)Smpl);
  __Ctrl(SMPLNUM, DEPTH[PopMenu1_Value[WIN_Depth]]);
  __Ctrl(SMPL_ST, ENABLE);
  
  //=============================显示开机提示信息页面===========================  
  SetColor(BLK, WHT);
  DispStr(0,      90, PRN, "                                        ");
  DispStr(0,      70, PRN, "                                        ");
#if   defined (APP1)
  DispStr(8,      90, PRN, "       Oscilloscope  APP1");
#elif defined (APP2) 
  DispStr(8,      90, PRN, "       Oscilloscope  APP2"); 
#endif  
  DispStr(8+26*8, 90, PRN,                            APP_VERSION);
  DispStr(8,      70, PRN, "        System Initializing...       ");
  __Ctrl(DELAYmS, 500); 
  
  ADC_StartConversion(ADC1);  
  ADC_StartConversion(ADC3);
  ADC_StartConversion(ADC2);  
  ADC_StartConversion(ADC4);
  memset(VRAM_PTR+TR1_pBUF, ~0,    900); 
  memcpy(VRAM_PTR+TAB_PTR,  PARAM,  90);  
  TPIRQ_Config();
  Gesture_Enable();                            //触摸屏手势使能
  CTP_Upgrade();                               //触摸屏固件升级程序
  
  //=============================第一次写固件自动校准===========================   
  Read_CalFlag();
  if(Cal_Flag == 1){  
    Cal_Flag = 0;
    SetColor(BLK, WHT);
    DispStr(8, 90, PRN, "                                        ");
    DispStr(8, 70, PRN, "                                        ");
    DispStr(8, 90, PRN, "      Run the calibration program...    ");
    DispStr(8, 70, PRN, "        Please wait a few seconds       ");
    Zero_Align();                              //垂直位移零点校正 
    Restore_OrigVal();                         //重置参数
    Save_Param();                              //保存参数
    Save_Kpg();
  }
  //=============================主界面显示=====================================   
  Read_Kpg();                                   //读取校准参数
  Load_Param();                                 //从U盘读取保存参数
  ClrScrn(DAR);                                 //背景清屏
  menu.menu_flag = 1;                           //menu主菜单
  menu.mflag  |= UPD;                           //menu选项
  menu.iflag  |= UPD;                           //menu子菜单
  Label_Flag  |= UPD;                           //游标
  Show_Title();                                 //显示
  Show_Menu();                                  //主菜单和选项   
  Update_Proc_All();                            //操作刷新
  Update_Label();                               //游标显示
  Battery_Show();              
  MenuCnt = 5000;                               //Menu主菜单第一次待机时间
  PD_Cnt      = PopMenu3_Value[SYS_Standy]*Unit;   //屏幕待机时间
  AutoPwr_Cnt = PopMenu3_Value[SYS_PowerOff]*Unit; //自动关机时间
  
  //========================检查 Licence 正确则关闭DEMO窗=======================   
  if(__Info(LIC_OK) == 1){  
    PopType &= ~DEMO_POP;  
    ClosePop();
  }
  else Demo_Pop();
  
  //===================================主循环程序===============================
  while(1){
    //=================读ADC数据=====================   
    SetColor(BLK, WHT);
    //Word2Hex(NumStr,  ADC1_2->CDR ); 
    //Word2Hex(NumStr,  ADC3_4->CDR ); 
    //====================待机=======================
    if(((PopMenu3_Value[SYS_Standy]!=0) && (PD_Cnt == 0))){
      __Ctrl(B_LIGHT,0);                   //关闭背光 
      Ctrl(PM_CTRL, FLASH1HZ);             //LED闪烁
      StdBy_Flag = 1;
    }
    //==================自动关机=====================
    if((PopMenu3_Value[SYS_PowerOff] != 0) && (AutoPwr_Cnt == 0)){
      Beep(500);
      __Ctrl(DELAYmS, 500);                //关机前蜂鸣器响0.5s提示 
      Ctrl(PM_CTRL, CHG_ACT);              //充电模式 LED长亮 
      Ctrl(PM_CTRL, PWR_OFF);              //power off
    }
    
    if(menu.menu_flag == 1)Show_Menu();
    if((PopType & DEMO_POP)&&!(PopType&(DAILOG_POP|PWR_POP|LIST_POP|FILE_POP)))
      MovePop();                           //未解锁是显示Demo窗口    
    if(About_Flag == 0){                   //显示About时，不刷新波形窗口
      Process();
      __DrawWindow(VRAM_PTR);
    }
    Keys_Detect();                         //按键扫描
    
    //===========隐藏菜单时，只有物理按键有效和触摸“S”键有效===========
    if((menu.menu_flag == 1)||(KeyIn == K_OK)||(KeyIn == K_RUN)||(KeyIn == K_PWR)
       ||(KeyIn == PWR_HOLD)||(KeyIn == RUN_HOLD)||(KeyIn == DOUBLE_K))
      Key_Flag = 1;
    else Key_Flag = 0;
    
    if(About_Flag == 1){                   //显示About时，只有“M”键和截图有效
      Key_Flag = 0;
      if((KeyIn == K_ACT)||(KeyIn == RUN_HOLD))
        Key_Flag = 1;
    }
    
    if(StdBy_Flag == 1){
      if((KeyIn == K_PWR)||(KeyIn == K_RUN))
        Key_Flag = 1;
      else
        Key_Flag = 0;
    }
    //=================================按键处理=================================     
    
    if(KeyIn && Key_Flag){       
      
      //==========有按键恢复待机和自动关机时间===============
      if(((PopMenu3_Value[SYS_Standy] != 0) &&(PD_Cnt == 0)) || (StdBy_Key == 1)){
        __Ctrl(B_LIGHT, PopMenu3_Value[SYS_BKLight]*10);
        Ctrl(PM_CTRL, CHG_ACT);          //充电模式 LED长亮 
        StdBy_Flag  = 0;
        StdBy_Key   = 0;
        KeyIn = 0;
      }
      PD_Cnt      = PopMenu3_Value[SYS_Standy]*Unit;   //待机时间 
      AutoPwr_Cnt = PopMenu3_Value[SYS_PowerOff]*Unit; //自动关机时间
      
      //=======================按键操作=====================
      switch (KeyIn){
        //-------------机械按键---------------- 
      case PWR_HOLD:
        Power_Pop("   Power Option  ", 75, 80, 56, 24*6);
        break;  
        
      case RUN_HOLD:                       //长按RUN键，截图快捷按键
        Beep(50); 
        __Ctrl(DELAYmS, 100);
        Beep(50); 
        FileInfo = Save_Bmp(PopMenu3_Value[SAVE_Bmp]);
        DispFileInfo(FileInfo);
        
        SetColor(DAR, ORN);
        Print_dT_Info(INV);                //显示T1-T2
        Update[T1F] &=~ UPD ;
        break;
        
      case K_PWR:                          //电源键
        if(PopType & PWR_POP){             //在关机窗口下，按电源键关闭窗口
          PopType &= ~PWR_POP;
          ClosePop();
        }else{
          __Ctrl(B_LIGHT,0);               //关闭背光 
          Ctrl(PM_CTRL, FLASH1HZ);         //LED闪烁 
          PD_Cnt = 0;
          StdBy_Key = 1;
          StdBy_Flag = 1;
        }
        break;
        
      case K_RUN:                         //RUN键
        if((PopType & PWR_POP)){          //在关机窗口下
          __Ctrl(B_LIGHT, 0);
          Save_One_Param(Option, SAVE_Bmp) ;
          Ctrl(PM_CTRL, PWR_OFF);         //power off
        }
        else{                             //做暂停、运行
          if(Status == STOP) {
            Status &= ~STOP;
            if(PopMenu1_Value[TRI_Sync] == SNGL)ADC_Start();
            if(PopMenu1_Value[TRI_Sync] == NORM)ADC_Start();
            Norm_Clr = 1;
            SNGL_Kflag = 1;
            Update_Proc_All();
          }
          else  {
            Status  |=  STOP;
            Ch1_Posi = PopMenu1_Value[CH1_Posi];
            Ch2_Posi = PopMenu1_Value[CH2_Posi];
            Ch3_Posi = PopMenu1_Value[CH3_Posi];
          }
          Update_Status();
        }
        break; 
        
        //-------------触摸模块----------------  
      case HOLD_K:                        //长按
        if(PopMenu3_Value[SYS_LongPress]==0){
          if(PopType & (FILE_POP)){ 
            ClosePop(); 
            menu.current = Menu_Temp[0];
            menu.menu_index[menu.current] = Menu_Temp[1];
            break;          
          }
          else if(!(PopType & ( DAILOG_POP))){ 
            Menu_Temp[0] = menu.current;
            Menu_Temp[1] = menu.menu_index[menu.current];
            
            ClosePop();   
            PopCnt = POP_TIME;                  //设定 Pop 自动关闭定时 5000mS
            menu.current = Option;
            menu.menu_index[menu.current] = 0;
            Cur_PopItem = 1;
            Show_PopMenu(Cur_PopItem);      //弹出子菜单_Pop
            List_Pop();
          }
        }
        break;
      case DOUBLE_K:                      //双击
        if(!PopMenu1_Value[TRI_Fit]){
          Auto_Fit();
          menu.iflag |= UPD;
        }
        break;
        
      case K_OK:
        if((PopType & PWR_POP)){          //关机窗口
          __Ctrl(B_LIGHT, 0);
          Save_Param();
          Ctrl(PM_CTRL, PWR_OFF);         //power off  
        }
        else if((PopType & FILE_POP)&&(menu.current == Option)  //文件子菜单窗口
                &&(menu.menu_index[menu.current] == 0)){
                  FileInfo = 1;
                  if(Cur_PopItem == SAVE_PAM) {
                    menu.current = Menu_Temp[0];
                    menu.menu_index[menu.current] = Menu_Temp[1];
                    Save_Param();
                    FileInfo = 0;
                    DispFileInfo(FileInfo);
                    menu.current = Option;
                    menu.menu_index[menu.current] = 0;
                    Show_PopMenu(Cur_PopItem);
                    break;
                  }
                  else if(Cur_PopItem == SAVE_BMP) {
                    ClosePop();
                    __DrawWindow(VRAM_PTR);
                    FileInfo = Save_Bmp(PopMenu3_Value[SAVE_Bmp]); 
                    List_Pop();
                  }
                  else if(Cur_PopItem == SAVE_DAT) {
                    FileInfo = Save_Dat(PopMenu3_Value[SAVE_Dat]);
                  }
                  else if(Cur_PopItem == SAVE_BUF) {
                    FileInfo = Save_Buf(PopMenu3_Value[SAVE_Buf]);
                  }
                  else if(Cur_PopItem == SAVE_CSV) {
                    FileInfo = Save_Csv(PopMenu3_Value[SAVE_Csv]);
                  }
                  else if(Cur_PopItem == LOAD_DAT) {
                    FileInfo = Load_Dat(PopMenu3_Value[LOAD_Dat]);
                  }
                  else if(Cur_PopItem == LOAD_BUT) {
                    FileInfo = Load_Buf(PopMenu3_Value[LOAD_Buf]);
                  }
                  else if(Cur_PopItem == SAVE_SVG) {
                    FileInfo = Save_Svg(PopMenu3_Value[SAVE_Svg]);
                    menu.current = Option;              //弹出File窗口
                    menu.menu_index[menu.current] = 0;
                    Show_PopMenu(Cur_PopItem);
                    List_Pop();
                  }
                  
                  Show_PopMenu(Cur_PopItem);
                  Show_Title();
                  DispFileInfo(FileInfo);
                  if(PopType & DAILOG_POP)  ClosePop();
                  break;
                }
        
        else if((menu.current == Option) && (menu.menu_index[menu.current] == 3)
                && (PopType & (LIST_POP |DAILOG_POP))){   //CAL校准选项
                  if(Cur_PopItem == CAL_ZERO) {
                    if(CalPop_Flag == 1){
                      Dialog_Pop("Auto Calibration?");
                      PopCnt = POP_TIME;
                      CalPop_Flag = 0;
                      break;
                    }
                    if(CalPop_Flag == 0){
                      if(PopType & DAILOG_POP){          //DAILOG_POP对话框选择
                        Save_Kpg(); 
                        ClosePop();
                        CalPop_Flag = 1;
                      }
                      else if(PopType & LIST_POP){       //MENU_POP对话框选择
                        if(Cur_PopItem == CAL_ZERO) {
                          ClosePop();
                          Tips_Pop("Waiting for Calibration ...");
                          __DrawWindow(VRAM_PTR);        //刷新界面
                          Zero_Align();
                          Update_Proc_All();
                          ClosePop();
                          Dialog_CalPop("Cal completed,Save data?",48,110,32,26*6);
                          PopCnt = POP_TIME;
                        }
                      }
                    }
                  }
                  else if(Cur_PopItem == RES_DATA) {
                    if(ResPop_Flag ==1){
                      Dialog_Pop("  Restore Data ?");
                      PopCnt = POP_TIME;
                      ResPop_Flag = 0;
                      break;
                    }
                    if(ResPop_Flag == 0){
                      if(PopType & DAILOG_POP){
                        menu.current = Oscillo;
                        menu.menu_index[Oscillo] = 0;
                        Save_Param();
                        ClosePop();
                        menu.mflag |= UPD;               //menu选项
                        Show_Menu();                     //主菜单和选项 
                        ResPop_Flag = 1;
                      }
                      else if(PopType & LIST_POP){
                        Restore_OrigVal();
                        menu.current = Option;
                        menu.menu_index[Option] = 3;
                        Show_Title();                   //显示
                        Show_Menu();                    //主菜单和选项   
                        Update_Proc_All();              //操作刷新
                        ClosePop();
                        Dialog_CalPop(" Restored,Save Setting?", 90, 50, 32, 26*6);
                        PopCnt = POP_TIME;                
                      }
                    }
                  }
                  break;
                }
        else if(!(PopType & LIST_POP)){ 
          if(menu.menu_flag){                          //隐藏菜单窗口
            MenuCnt = 0;
            menu.menu_flag = 0;
            ParamTab[M_WX] = 300;
            Clear_Label_R(DAR);                        //擦除右栏
          }
          else{                                        //弹出菜单窗口
            if(__Info(LIC_OK) == 1);                   //切换窗口时demo复位
            else if((ParamTab[PXx1]+ParamTab[PWx1]) >= (WIDTH_MINI+1))Demo_Pop();
            ParamTab[M_WX] = WIDTH_MINI;
            menu.menu_flag = 1;
            Show_Menu();
            menu.mflag |= UPD;
          }
        }
        break;
        
      case K_ACT:
        if(PopType & PWR_POP){           //在关机窗口下，按电源键关闭窗口
          PopType &= ~PWR_POP;
          ClosePop();
        }
        
        else if(!(PopType & (LIST_POP|DAILOG_POP|FILE_POP))){ 
          //无子窗口时，打开子窗口
          PopCnt = POP_TIME;                 // 设定 Pop 自动关闭定时 5000mS
          Cur_PopItem = 1;               // 子窗口默认选项为第一选项
          Show_PopMenu(Cur_PopItem);     //弹出子菜单_Pop
          if(PopType & FILE_POP){        //如果弹出文件管理子窗口，记录当前页和当前选项
            Menu_Temp[0] = menu.current;
            Menu_Temp[1] = menu.menu_index[menu.current];
          }
          if((menu.menu_index[menu.current] != 5)||(menu.current == 0))
            List_Pop();                  //电池电压和about不弹出窗口
        }
        
        else if(PopType & (LIST_POP|DAILOG_POP|FILE_POP)){ 
          //有子窗口时，关闭子窗口          
          if(PopType & FILE_POP){        //文件管理子窗口,恢复打开时的当前页和选项
            menu.current = Menu_Temp[0];
            menu.menu_index[menu.current] = Menu_Temp[1];
          } 
          ClosePop();
          CalPop_Flag  = 1;             //Auto_Cal?
          ResPop_Flag  = 1;             //Restore?
          Windows_Flag = 0;             //关闭windows
          Update_Windows();       
        }
        break;
        
      case K_UP:
        if((PopType & LIST_POP)|| (Windows_Pop == 1)){   //子菜单Pop选择
          if((menu.current == Option) && (menu.menu_index[menu.current] == 1) 
             && (PopMenu3_Value[WAVE_Type] > 0)){
               if(Cur_PopItem <= 1)           //menu_key_chose
                 Cur_PopItem = Cur_Limit-1 ;  //模拟输出时，DUTY不循环
               else Cur_PopItem--;            
             }else{
               if(Cur_PopItem <= 1)           //menu_key_chose
                 Cur_PopItem = Cur_Limit ;
               else Cur_PopItem--;
             }
          Show_PopMenu(Cur_PopItem);
          menu.mflag &= ~UPD;
          menu.iflag &= ~UPD;
      CalPop_Flag = 1;
          ResPop_Flag = 1;
        }
        else if(PopType & FILE_POP){         //文件管理Pop时按键选择
          menu.current = Option;
          menu.menu_index[menu.current] = 0;
          if(Cur_PopItem <= 1)               //menu_key_chose
            Cur_PopItem = Cur_Limit ;
          else Cur_PopItem--;
          Show_PopMenu(Cur_PopItem);
          menu.mflag &= ~UPD;
          menu.iflag &= ~UPD;
        }
        else if(!(PopType & (DAILOG_POP | PWR_POP))){     //主菜单选择
          if(menu.menu_index[menu.current] <= 0)          //menu_key_chose
            menu.menu_index[menu.current] = Menu_Limit[menu.current]-1;
          else 
            menu.menu_index[menu.current]--;
          menu.iflag |= UPD;
        }
        break;
        
      case K_DOWN:
        if((PopType & LIST_POP)|| (Windows_Pop == 1)){
          if((menu.current == Option)&&
             (menu.menu_index[menu.current] == 1)
               &&(PopMenu3_Value[WAVE_Type] > 0)){
                 if(Cur_PopItem >= Cur_Limit-1)           //menu_key_chose
                   Cur_PopItem = 1 ;
                 else Cur_PopItem++;
                 
               }else{
                 if(Cur_PopItem >= Cur_Limit  )           //menu_key_chose
                   Cur_PopItem = 1;
                 else 
                   Cur_PopItem++;
               }
          Show_PopMenu(Cur_PopItem);
          menu.mflag &= ~UPD;
          menu.iflag &= ~UPD;
          CalPop_Flag = 1;
          ResPop_Flag = 1;
        }
        else if(PopType & FILE_POP){                      //文件管理Pop时按键
          menu.current = Option;
          menu.menu_index[menu.current] = 0;
          if(Cur_PopItem >= Cur_Limit  )                  //menu_key_chose
            Cur_PopItem = 1;
          else 
            Cur_PopItem++;
          Show_PopMenu(Cur_PopItem);
          menu.mflag &= ~UPD;
          menu.iflag &= ~UPD;
        }
        else if(!(PopType & (DAILOG_POP | PWR_POP))){
          if(menu.menu_index[menu.current] >= Menu_Limit[menu.current]-1)
            menu.menu_index[menu.current] = 0;            //menu_key_chose
          else 
            menu.menu_index[menu.current]++;
          menu.iflag |= UPD;
        }
        break;        
        
      case K_LEFT:
        
        if(PopType & FILE_POP) {                          //文件管理Pop时按键
          PMenu_Proc(dec, Cur_PopItem, 0);
          menu.mflag &= ~UPD;
          menu.iflag &= ~UPD;
        }
        else {
          if((PopType & LIST_POP)|| (Windows_Pop == 1)) {
            PMenu_Proc(dec, Cur_PopItem, 0);
            CalPop_Flag = 1;
            ResPop_Flag = 1;
          }
          else if(!(PopType & (DAILOG_POP | PWR_POP)))  Item_Proc(dec);
        }
        break;
        
      case K_RIGHT:
        
        if(PopType & FILE_POP) {                      //文件管理Pop时按键
          PMenu_Proc(add, Cur_PopItem, 0);
          menu.mflag &= ~UPD;
          menu.iflag &= ~UPD;
        }
        else{
          if((PopType & LIST_POP) || (Windows_Pop == 1)) {
            PMenu_Proc(add, Cur_PopItem, 0);
            CalPop_Flag = 1;
            ResPop_Flag = 1;
          }
          else if(!(PopType & (DAILOG_POP | PWR_POP)))   Item_Proc(add);
        }
        break;
        
      }//----switch end-----
      if((KeyIn == DOUBLE_K)){ 
        if(!PopMenu1_Value[TRI_Fit])Beep(50);        //开Auto_Fit时，双击响声
      }
      else Beep(50);
      
      KeyIn = 0;
      Update_Label();
    }//---Key_In end------
    
    if(About_Flag == 0){                             //测量数据定时刷新
      if((Label_Cnt == 50)){
        Label_Cnt = 0;
        Label_Flag |= UPD;
        Update_Label();   
        Print_dT_Info(INV);
        Print_dV_Info(INV);
        Battery_update();
        if((menu.menu_flag == 1) && (menu.current == Measure))Show_Measure();
      }else Label_Cnt++;
    }
  }
}

/******************************** END OF FILE *********************************/
