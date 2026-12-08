/********************* (C) COPYRIGHT 2014 e-Design Co.,Ltd. ********************
 File Name : FAT12.h  
 Version   : DS202 Ver 1.0                                         Author : bure
*******************************************************************************/
#ifndef __FAT12_H
#define __FAT12_H
#include "STM32F30x.h"

//-------FLASH-----W25Q64BV--------------------------------------------------//
#define FILE_BASE_8M    0x7000     /*file area start address */ 
#define ROOT_BASE_8M    0x3000     /* root directory start address*/ 
#define FAT_LEN_8M      0x1000 
#define FAT1_BASE_8M    0x1000     /* FAT1 area start address*/ 
#define FAT2_BASE_8M    0x2000     /* FAT2 area start address*/ 
#define SEC_LEN_8M      0x1000     /* sector length */ 
#define FAT1_SEC_8M     0x1        /* FAT1 sector count*/ 
#define FAT2_SEC_8M     0x1        /* FAT2 sector count*/ 
#define FAT_END_8M      0x7FF      /* link end*/ 

#define OK           0             /* operation done*/ 
#define SEC_ERR      1             /* sector read/write error*/ 
#define FAT_ERR      2             /* FAT table read/write error*/ 
#define OVER         3             /* operation overflow*/ 
#define NEW          4             /* blank/new directory entry*/ 
#define SUM_ERR      6             /* checksum error*/ 

#define VER_ERR      1             /* version error*/ 
#define NO_FILE      2             /* file does not exist*/ 
#define FILE_RW_ERR  3             /* sector read error*/ 
#define DISK_RW_ERR  4             /* disk error*/ 

#define OW           0             /* or write (data changes from 0 to 1 by rewriting)*/ 
#define RW           1             /* rewrite*/ 

extern u8 Clash;

u8   ReadFileSec(u8* Buffer, u16* Cluster);
u8   ReadDiskData(u8* pBuffer, u32 ReadAddr, u16 Lenght);
u8   NextCluster(u16* Cluster);
u8   ProgFileSec(u8* Buffer, u16* Cluster);
u8   ProgDiskPage(u8* Buffer, u32 ProgAddr);
u8   SeekBlank(u8* Buffer, u16* Cluster);
u8   SetCluster(u8* Buffer, u16* Cluster);
u8   OpenFileRd(u8* Buffer, u8* FileName, u16* Cluster, u32* pDirAddr);
u8   OpenFileWr(u8* Buffer, u8* FileName, u16* Cluster, u32* pDirAddr);
u8   CloseFile(u8* Buffer, u32 Lenght, u16* Cluster, u32* pDirAddr);
void ExtFlash_PageWrite(u8* pBuffer, u32 WriteAddr, u8 Mode);
int  Init_Fat_Value(void);
#endif
/********************************* END OF FILE ********************************/
