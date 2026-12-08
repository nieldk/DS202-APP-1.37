;/********************* (C) COPYRIGHT 2014 e-Design Co.,Ltd. *******************
; Option.h  For DFU Ver3.3x                                      Author : bure
;******************************************************************************/
;/*--------------------------- APP type build options ------------------------------*/
  #define APP1
//#define APP2
 /*also change the icf file start address, APP1->0x8000, APP2->0x20000*/
;/*--------------------------- Machine type build options ------------------------------*/
  #define TYPE_DS202
  //#define TYPE_DS201
  //#define TYPE_DS203
;/*--------------------------- OEM type build options ------------------------------*/
  #define GENERAL
  //#define SEEED
  //#define OEM_AES
;/*--------------------------- LCD type build options ------------------------------*/
  #define LCD_ILI_9341
  //#define LCD_ST_7781
  //#define LCD_R61509
  //#define LCD_ILI_9327
;/*--------------------------- LCD interface type options ------------------------------*/
  //#define LCD_FSMC
  #define LCD_GPIO
;/*--------------------------- USB disk type build options ------------------------------*/
  #define FLASH_DISK_8M
  //#define FLASH_DISK_2M
  //#define MICRO_SD

;/*********************************  END OF FILE  *****************************/
