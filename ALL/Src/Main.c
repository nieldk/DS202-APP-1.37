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
  1.Change the channel icons to "A" and "B", add the 10x14 font 
  2.Add X10 option; V1-V2 and measured values convert automatically when the probe is plugged in 
  3.Tidy up the format 
  4.Save_Kpg parameter count increased to 20, Save_Kpg(); Param is reset on calibration
  5.X_Window horizontal window
  6.Add svg file saving; fix the Pop opening after saving when the storage depth is 8K 
  7.File saving: accumulate all parameters in Save_One_Param() 
  8.Optimize the automatic trigger line setting of Auto_Fit;
  9.Optimize the build for both speed and size
  10.Optimize the Mid mode selection
  11.Change the version info shown at power on;
  12.Add __Disp_OEM, and show the matching icon depending on the OEM;
  13.Optimize the High-balance mode selection
  14.Optimize the CSV file format, change 0x00 to 0x20 (space)
  15.Add Show_Item_One();
  16.DAT file saves Vol, Coupl, Probe, TRI_Mode; LOAD_DAT restores the saved environment
  17.DAT file ok
  18.Add X10 to the BUF and CSV files
  19.Optimize Auto_Fit

  1.29Beta0326
  use the simulated I2C instead
  fix the backlight bug after standby
  1.Power key short press and long press
  2.Touch does not wake from standby (StdBy_Flag)
  3.Short power press enters standby (StdBy_Key)  

  APP V1.30
  keep the DFU_OEM screen when entering the APP, only update the version info
  Beep does not sound when the clock signal is low (output off)

  APP V1.32
  OUT_BZ pin held high all the time, power consumption  
  For versions before DFU 3.50, redefine the OUT_BZ pin attribute in SPI_Config()
  with the menu hidden, the power off screen can be called up
  Select APP1 or APP2 in Option.h
  Add APP2 saved parameter settings in File.c, not shared with APP1
  rename the file
  APP V1.33
  fix the reversed A-B problem of Channel C

APP V1.34:
  1.Improve the waveform display precision below 5us time base: KS[];
  2.Optimize ADC;
  3.Fix sliding in the Product sub-item of Page3;
  4.Add the Pop sub-window auto close time: POP_TIME
APP V1.35:
  1.Add a File window shortcut switch
APP V1.36:
  1.SCAN mode  
  2.Fix jitter of the 8K end data
 
APP V1.37: 
  1.Fix waveform jitter after 1ms, where the read happened as soon as the storage depth was full
  2.Add SmplCnt check: read only after half of the buffer is filled

*******************************************************************************/

typedef void (*pFunc)(void);
void MSD_Disk_Config(void);
void Set_Licence(u16 x, u16 y);

//===============================APP version======================================
u8  APP_VERSION[] = "V1.37";   //must not exceed 12 characters

u8  Key_Flag    = 0; 
u8  CalPop_Flag = 1, ResPop_Flag = 1; 
u8  Menu_Temp[5], NumStr[20];
u16 FileInfo,     Label_Cnt;

void main(void)
{
  //===============================System initialization===================================
  __Ctrl(SYS_CFG, RCC_DEV | TIM_DEV | GPIO_OPA | ADC_DAC  );
  SPI_Config();
#if   defined (APP1)  
  NVIC_SetVectorTable(NVIC_VectTab_FLASH, 0x8000);      //first partition APP
#elif defined (APP2)  
  NVIC_SetVectorTable(NVIC_VectTab_FLASH, 0x20000);     //second partition APP
#endif  
  SysTick_Config(SystemCoreClock/1000);                 //SysTick = 1mS
  __Ctrl(B_LIGHT, 50);                                  //turn on the LCD backlight at 50%
  Ctrl(PM_CTRL, CHG_ACT);                               //charge mode, LED steady on
  __Ctrl(BUZZVOL, 50);                                  //set the buzzer volume (0~100%) 
  Beep(200);                                            //200mS                                     
  USB_MSD_Config();
  Init_Fat_Value();
  TIM6_Config(); 
  __Ctrl(SMPL_ST, DISABLE);
  __Ctrl(SMPL_ST, SIMULTANEO);
  __Ctrl(SMPLBUF, (u32)Smpl);
  __Ctrl(SMPLNUM, DEPTH[PopMenu1_Value[WIN_Depth]]);
  __Ctrl(SMPL_ST, ENABLE);
  
  //=============================Show the power-on message page===========================  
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
  Gesture_Enable();                            //touch screen gesture enable
  CTP_Upgrade();                               //touch screen firmware upgrade program
  
  //=============================Automatic calibration on the first firmware write===========================   
  Read_CalFlag();
  if(Cal_Flag == 1){  
    Cal_Flag = 0;
    SetColor(BLK, WHT);
    DispStr(8, 90, PRN, "                                        ");
    DispStr(8, 70, PRN, "                                        ");
    DispStr(8, 90, PRN, "      Run the calibration program...    ");
    DispStr(8, 70, PRN, "        Please wait a few seconds       ");
    Zero_Align();                              //vertical offset zero point correction 
    Restore_OrigVal();                         //reset parameters
    Save_Param();                              //save parameters
    Save_Kpg();
  }
  //=============================Main screen display=====================================   
  Read_Kpg();                                   //read the calibration parameters
  Load_Param();                                 //read the saved parameters from the USB disk
  ClrScrn(DAR);                                 //background clear screen
  menu.menu_flag = 1;                           //menu main menu
  menu.mflag  |= UPD;                           //menu options
  menu.iflag  |= UPD;                           //menu sub menu
  Label_Flag  |= UPD;                           //cursor
  Show_Title();                                 //display
  Show_Menu();                                  //main menu and options   
  Update_Proc_All();                            //operation refresh
  Update_Label();                               //cursor display
  Battery_Show();              
  MenuCnt = 5000;                               //Menu main menu first standby time
  PD_Cnt      = PopMenu3_Value[SYS_Standy]*Unit;   //screen standby time
  AutoPwr_Cnt = PopMenu3_Value[SYS_PowerOff]*Unit; //auto power off time
  
  //========================If the licence is valid, close the DEMO window=======================   
  if(__Info(LIC_OK) == 1){  
    PopType &= ~DEMO_POP;  
    ClosePop();
  }
  else Demo_Pop();
  
  //===================================Main loop===============================
  while(1){
    //=================Read ADC data=====================   
    SetColor(BLK, WHT);
    //Word2Hex(NumStr,  ADC1_2->CDR ); 
    //Word2Hex(NumStr,  ADC3_4->CDR ); 
    //====================Standby=======================
    if(((PopMenu3_Value[SYS_Standy]!=0) && (PD_Cnt == 0))){
      __Ctrl(B_LIGHT,0);                   //turn off the backlight 
      Ctrl(PM_CTRL, FLASH1HZ);             //LED blink
      StdBy_Flag = 1;
    }
    //==================Auto power off=====================
    if((PopMenu3_Value[SYS_PowerOff] != 0) && (AutoPwr_Cnt == 0)){
      Beep(500);
      __Ctrl(DELAYmS, 500);                //buzzer sounds 0.5s before power off as a prompt 
      Ctrl(PM_CTRL, CHG_ACT);              //charge mode, LED steady on 
      Ctrl(PM_CTRL, PWR_OFF);              //power off
    }
    
    if(menu.menu_flag == 1)Show_Menu();
    if((PopType & DEMO_POP)&&!(PopType&(DAILOG_POP|PWR_POP|LIST_POP|FILE_POP)))
      MovePop();                           //when not unlocked, show the Demo window    
    if(About_Flag == 0){                   //do not refresh the waveform window while About is shown
      Process();
      __DrawWindow(VRAM_PTR);
    }
    Keys_Detect();                         //key scan
    
    //===========With the menu hidden, only the physical keys and the touch "S" key work===========
    if((menu.menu_flag == 1)||(KeyIn == K_OK)||(KeyIn == K_RUN)||(KeyIn == K_PWR)
       ||(KeyIn == PWR_HOLD)||(KeyIn == RUN_HOLD)||(KeyIn == DOUBLE_K))
      Key_Flag = 1;
    else Key_Flag = 0;
    
    if(About_Flag == 1){                   //while About is shown, only the "M" key and the screenshot are valid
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
    //=================================Key handling=================================     
    
    if(KeyIn && Key_Flag){       
      
      //==========A key press restores the standby and auto power off time===============
      if(((PopMenu3_Value[SYS_Standy] != 0) &&(PD_Cnt == 0)) || (StdBy_Key == 1)){
        __Ctrl(B_LIGHT, PopMenu3_Value[SYS_BKLight]*10);
        Ctrl(PM_CTRL, CHG_ACT);          //charge mode, LED steady on 
        StdBy_Flag  = 0;
        StdBy_Key   = 0;
        KeyIn = 0;
      }
      PD_Cnt      = PopMenu3_Value[SYS_Standy]*Unit;   //standby time 
      AutoPwr_Cnt = PopMenu3_Value[SYS_PowerOff]*Unit; //auto power off time
      
      //=======================Key operation=====================
      switch (KeyIn){
        //-------------mechanical keys---------------- 
      case PWR_HOLD:
        Power_Pop("   Power Option  ", 75, 80, 56, 24*6);
        break;  
        
      case RUN_HOLD:                       //long press of the RUN key, screenshot shortcut
        Beep(50); 
        __Ctrl(DELAYmS, 100);
        Beep(50); 
        FileInfo = Save_Bmp(PopMenu3_Value[SAVE_Bmp]);
        DispFileInfo(FileInfo);
        
        SetColor(DAR, ORN);
        Print_dT_Info(INV);                //show T1-T2
        Update[T1F] &=~ UPD ;
        break;
        
      case K_PWR:                          //power key
        if(PopType & PWR_POP){             //in the power off window, the power key closes the window
          PopType &= ~PWR_POP;
          ClosePop();
        }else{
          __Ctrl(B_LIGHT,0);               //turn off the backlight 
          Ctrl(PM_CTRL, FLASH1HZ);         //LED blink 
          PD_Cnt = 0;
          StdBy_Key = 1;
          StdBy_Flag = 1;
        }
        break;
        
      case K_RUN:                         //RUN key
        if((PopType & PWR_POP)){          //in the power off window
          __Ctrl(B_LIGHT, 0);
          Save_One_Param(Option, SAVE_Bmp) ;
          Ctrl(PM_CTRL, PWR_OFF);         //power off
        }
        else{                             //do pause and run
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
        
        //-------------touch module----------------  
      case HOLD_K:                        //long press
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
            PopCnt = POP_TIME;                  //set the Pop auto close timer to 5000mS
            menu.current = Option;
            menu.menu_index[menu.current] = 0;
            Cur_PopItem = 1;
            Show_PopMenu(Cur_PopItem);      //open the sub menu Pop
            List_Pop();
          }
        }
        break;
      case DOUBLE_K:                      //double click
        if(!PopMenu1_Value[TRI_Fit]){
          Auto_Fit();
          menu.iflag |= UPD;
        }
        break;
        
      case K_OK:
        if((PopType & PWR_POP)){          //power off window
          __Ctrl(B_LIGHT, 0);
          Save_Param();
          Ctrl(PM_CTRL, PWR_OFF);         //power off  
        }
        else if((PopType & FILE_POP)&&(menu.current == Option)  //file sub menu window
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
                    menu.current = Option;              //open the File window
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
                && (PopType & (LIST_POP |DAILOG_POP))){   //CAL calibration options
                  if(Cur_PopItem == CAL_ZERO) {
                    if(CalPop_Flag == 1){
                      Dialog_Pop("Auto Calibration?");
                      PopCnt = POP_TIME;
                      CalPop_Flag = 0;
                      break;
                    }
                    if(CalPop_Flag == 0){
                      if(PopType & DAILOG_POP){          //DAILOG_POP dialog selection
                        Save_Kpg(); 
                        ClosePop();
                        CalPop_Flag = 1;
                      }
                      else if(PopType & LIST_POP){       //MENU_POP dialog selection
                        if(Cur_PopItem == CAL_ZERO) {
                          ClosePop();
                          Tips_Pop("Waiting for Calibration ...");
                          __DrawWindow(VRAM_PTR);        //refresh the interface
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
                        menu.mflag |= UPD;               //menu options
                        Show_Menu();                     //main menu and options 
                        ResPop_Flag = 1;
                      }
                      else if(PopType & LIST_POP){
                        Restore_OrigVal();
                        menu.current = Option;
                        menu.menu_index[Option] = 3;
                        Show_Title();                   //display
                        Show_Menu();                    //main menu and options   
                        Update_Proc_All();              //operation refresh
                        ClosePop();
                        Dialog_CalPop(" Restored,Save Setting?", 90, 50, 32, 26*6);
                        PopCnt = POP_TIME;                
                      }
                    }
                  }
                  break;
                }
        else if(!(PopType & LIST_POP)){ 
          if(menu.menu_flag){                          //hidden menu window
            MenuCnt = 0;
            menu.menu_flag = 0;
            ParamTab[M_WX] = 300;
            Clear_Label_R(DAR);                        //erase the right column
          }
          else{                                        //open the popup menu window
            if(__Info(LIC_OK) == 1);                   //reset the demo when switching windows
            else if((ParamTab[PXx1]+ParamTab[PWx1]) >= (WIDTH_MINI+1))Demo_Pop();
            ParamTab[M_WX] = WIDTH_MINI;
            menu.menu_flag = 1;
            Show_Menu();
            menu.mflag |= UPD;
          }
        }
        break;
        
      case K_ACT:
        if(PopType & PWR_POP){           //in the power off window, the power key closes the window
          PopType &= ~PWR_POP;
          ClosePop();
        }
        
        else if(!(PopType & (LIST_POP|DAILOG_POP|FILE_POP))){ 
          //open the sub-window when there is none
          PopCnt = POP_TIME;                 // set the Pop auto close timer to 5000mS
          Cur_PopItem = 1;               // the sub-window default option is the first option
          Show_PopMenu(Cur_PopItem);     //open the sub menu Pop
          if(PopType & FILE_POP){        //if the file manager sub-window is popped up, record the current page and option
            Menu_Temp[0] = menu.current;
            Menu_Temp[1] = menu.menu_index[menu.current];
          }
          if((menu.menu_index[menu.current] != 5)||(menu.current == 0))
            List_Pop();                  //battery voltage and about do not pop up a window
        }
        
        else if(PopType & (LIST_POP|DAILOG_POP|FILE_POP)){ 
          //close the sub-window if there is one          
          if(PopType & FILE_POP){        //file manager sub-window, restore the current page and option from when it was opened
            menu.current = Menu_Temp[0];
            menu.menu_index[menu.current] = Menu_Temp[1];
          } 
          ClosePop();
          CalPop_Flag  = 1;             //Auto_Cal?
          ResPop_Flag  = 1;             //Restore?
          Windows_Flag = 0;             //close windows
          Update_Windows();       
        }
        break;
        
      case K_UP:
        if((PopType & LIST_POP)|| (Windows_Pop == 1)){   //sub menu Pop selection
          if((menu.current == Option) && (menu.menu_index[menu.current] == 1) 
             && (PopMenu3_Value[WAVE_Type] > 0)){
               if(Cur_PopItem <= 1)           //menu_key_chose
                 Cur_PopItem = Cur_Limit-1 ;  //for analog output, DUTY does not cycle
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
        else if(PopType & FILE_POP){         //key selection while the file manager Pop is open
          menu.current = Option;
          menu.menu_index[menu.current] = 0;
          if(Cur_PopItem <= 1)               //menu_key_chose
            Cur_PopItem = Cur_Limit ;
          else Cur_PopItem--;
          Show_PopMenu(Cur_PopItem);
          menu.mflag &= ~UPD;
          menu.iflag &= ~UPD;
        }
        else if(!(PopType & (DAILOG_POP | PWR_POP))){     //main menu selection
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
        else if(PopType & FILE_POP){                      //keys while the file manager Pop is open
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
        
        if(PopType & FILE_POP) {                          //keys while the file manager Pop is open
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
        
        if(PopType & FILE_POP) {                      //keys while the file manager Pop is open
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
        if(!PopMenu1_Value[TRI_Fit])Beep(50);        //with Auto_Fit on, sound on double click
      }
      else Beep(50);
      
      KeyIn = 0;
      Update_Label();
    }//---Key_In end------
    
    if(About_Flag == 0){                             //refresh the measurement data periodically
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
