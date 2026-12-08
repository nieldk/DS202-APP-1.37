;/******************** (C) COPYRIGHT 2014 e-Design Co.,Ltd. ********************
; File Name : Display.s
; Version   : For DS202 Ver 1.0 With STM32F303VC                  Author : bure
;******************************************************************************/
    RSEG VIEW:CODE(3)
    PRESERVE8

    IMPORT    __SetPosi
    IMPORT    __SendPixels

BACKGROUND    = 0x0000         ;// background color
GRID_COLOR    = 0x7BEF         ;// color of the background grid lines
WR            = 0x800          ;// Gpio Pin 11
P_HID         = 0x01
L_HID         = 0x02
D_HID         = 0x01
W_HID         = 0x04
                               ;//    0 ~  409: LCD Col Buffer 
P_TAB         =  410           ;//  410 ~  499: ParamTab 
A_BUF         =  500           ;//  500 ~  799: Wave Track#1 Buffer
B_BUF         =  800           ;//  800 ~ 1099: Wave Track#2_Buffer 
C_BUF         = 1100           ;// 1100 ~ 1399: Wave Track#3_Buffer 
P_BUF         = 1400           ;// 1400 ~ 8191: Pop Buffer


CH_A          = P_TAB+2*0      ;// Wave Track#1 Flag
CH_B          = P_TAB+2*1      ;// Wave Track#2 Flag
CH_C          = P_TAB+2*2      ;// Wave Track#3 Flag
CCHA          = P_TAB+2*18     ;// Wave Track#1 Color
CCHB          = P_TAB+2*19     ;// Wave Track#2 Color
CCHC          = P_TAB+2*20     ;// Wave Track#3 Color
M_X0          = P_TAB+2*30     ;// start position X0 of the waveform display window
M_Y0          = P_TAB+2*31     ;// start position Y0 of the waveform display window
M_WX          = P_TAB+2*32     ;// horizontal width of the waveform display window WX
POPF          = P_TAB+2*33     ;// Pop Flag
PXx1          = P_TAB+2*34     ;// Pop X Position
PWx1          = P_TAB+2*35     ;// Pop Width
PYx2          = P_TAB+2*36     ;// Pop Y Position *2
PHx2          = P_TAB+2*37     ;// Pop Hight *2

    EXPORT  Align00
    EXPORT  Align01
    EXPORT  Align02
    EXPORT  Align03
    EXPORT  Align04
    EXPORT  Align05
    EXPORT  Align06
    EXPORT  Align07
    EXPORT  Align08
    EXPORT  Align09
    EXPORT  Align10
    EXPORT  Align11

;//=============================================================================
;//                  Assembly subroutines for the View window waveform display
;//=============================================================================
;// void __DrawWindow(u32 VRAM_Addr)
;//=============================================================================
    EXPORT  __DrawWindow
    NOP.W
    NOP.W
__DrawWindow
    PUSH    {R4-R12,LR}
    NOP.W                      ;// R0: VRAM start pointer
    LDRH    R1,  [R0, #M_WX]   ;// horizontal start position of the popup window
    MOV     R2,  #0            ;// initial column count
    LDRH    R11, [R0, #PXx1]   ;// horizontal start position of the popup window
    LDRH    R12, [R0, #PWx1]   ;// horizontal width of the popup window
    ADD     R12, R11, R12      ;// horizontal end position of the popup window
    ADD     R10,  R0,  #P_BUF  ;// initial value of the popup window buffer pointer

;//----------- draw background ----------//
Draw_Loop
    CMP     R2,  #0
    ITT     EQ
    BLEQ    Buld_0             ;// build the background data of the outer edge column buffer 
    BEQ     Draw_Wave
    ADDS    R3,  R1, #2        ;// WIDTH+2
    CMP     R2,  R3
    ITT     EQ
    BLEQ    Buld_0             ;// build the background data of the outer edge column buffer
    BEQ     Draw_Wave

    CMP     R2,  #1
    ITT     EQ
    BLEQ    Buld_1             ;// build the background data of the edge line column buffer
    BEQ     Draw_Wave
    ADDS    R3,  R1, #1        ;// WIDTH+1
    CMP     R2,  R3
    ITT     EQ
    BLEQ    Buld_1             ;// build the background data of the edge line column buffer
    BEQ     Draw_Wave

    SUBS    R3,  R2, #1
    MOVS    R6,  #25
    UDIV    R5,  R3, R6                
    MULS    R5,  R5, R6
    SUBS    R5,  R3, R5
    ITT     EQ
    BLEQ    Buld_4             ;// build the background data of the grid line column buffer
    BEQ     Draw_Wave

    MOVS    R6,  #5
    UDIV    R5,  R3, R6
    MULS    R5,  R5, R6
    SUBS    R5,  R3, R5
    ITT     EQ
    BLEQ    Buld_3             ;// build the background data of the grid point column buffer
    BEQ     Draw_Wave
    BL      Buld_2             ;// build the background data of the in-grid column buffer

;//--------- draw waveform curve --------//
Draw_Wave
    CMP     R2,  #3            ;// from 3 to 299
    BCC     Horizontal
    CMP     R2,  R1            ;// WIDTH
    BCS     Horizontal

    LDRH    R3,  [R0, #CH_A]   ;// get the blanking flag of the CH_A waveform curve
    TST     R3,  #W_HID
    ITTT    EQ
    MOVEQ   R3,  #CCHA         ;// R3 = CH_A waveform curve color table offset
    ADDEQ   R4,  R0, #A_BUF
    BLEQ    Draw_Analog

    LDRH    R3,  [R0, #CH_B]   ;// get the blanking flag of the CH_B waveform curve
    TST     R3,  #W_HID
    ITTT    EQ
    MOVEQ   R3,  #CCHB         ;// R3 = CH_B waveform curve color table offset
    ADDEQ   R4,  R0, #B_BUF
    BLEQ    Draw_Analog

    LDRH    R3,  [R0, #CH_C]   ;// get the blanking flag of the CH_C waveform curve
    TST     R3,  #W_HID
    ITTT    EQ
    MOVEQ   R3,  #CCHC         ;// R3 = CH_C waveform curve color table offset
    ADDEQ   R4,  R0, #C_BUF
    BLEQ    Draw_Analog

;//------- draw horizontal cursors ------//
Horizontal
    CMP     R2,  #0
    ITT     EQ
    BLEQ    Cursor_0           ;// draw the cursor end points in the outer edge column
    BEQ     Vertical
    ADDS    R3,  R1, #2        ;// WIDTH+2
    CMP     R2,  R3             
    ITT     EQ
    BLEQ    Cursor_0           ;// draw the cursor end points in the outer edge column
    BEQ     Vertical

    CMP     R2,  #1
    ITT     EQ
    BLEQ    Cursor_1           ;// draw the cursor end points on the edge line column
    BEQ     Vertical
    ADDS    R3,  R1, #1        ;// WIDTH+1
    CMP     R2,  R3             
    ITT     EQ
    BLEQ    Cursor_1           ;// draw the cursor end points on the edge line column
    BEQ     Vertical

    CMP     R2,  #2
    ITT     EQ
    BLEQ    Cursor_2           ;// draw the cursor end points in the inner edge column
    BEQ     Vertical
    CMP     R2,  R1            ;// WIDTH 
    IT      EQ
    BLEQ    Cursor_2           ;// draw the cursor end points in the inner edge column
    BEQ     Vertical
    BL      Cursor_3           ;// draw cursor lines in the remaining columns

;//------- draw vertical cursors ------//
Vertical
    BL      Cursor_4

;//--------- draw popup window --------//

    LDRH    R3,  [R0, #POPF]   ;// get the blanking flag of the popup window
    TST     R3,  #P_HID
    BNE     Send
    CMP     R2,  R11           ;// check: popup window column processing starts
    BLT     Send
    CMP     R2,  R12           ;// check: popup window column processing ends
    IT      LT
    BLLT    Draw_Pop           ;// column count is inside the popup window

;//--------- show column data --------//
Send
    BL      Send_LCD           ;// transfer one column of data from the buffer to the LCD
    ADDS    R3,  R1, #2        ;// WIDTH+2
    CMP     R2,  R3             
    ITT     NE
    ADDNE   R2,  R2, #1
    BNE     Draw_Loop          ;// process the next column of display data

    POP     {R4-R12,PC}
;//=============================================================================
; Draw_Analog(R2:Col, R3:ColorNum, R4:pDat)   draw an analog waveform curve  Used: R3-R7
;//=============================================================================
    NOP.W
    NOP.W
    NOP
Draw_Analog
    ADD     R4,  R4, R2
    LDRB    R5,  [R4]          ;// get the waveform data of the current column n1
    LDRB    R4,  [R4, #-1]     ;// get the waveform data of the previous column n0
Analog0
    CMP     R4,  #199          ;// top end truncation R4 >= 200
    IT      HI
    BXHI    LR
    CMP     R4,  #0            ;// bottom end truncation R4 = 0
    IT      EQ
    BXEQ    LR

    CMP     R5,  R4
    ITTEE   CS                 ;// R5 = | n1 - n0 |
    MOVCS   R6,  R4
    SUBCS   R5,  R5, R4
    MOVCC   R6,  R5            ;// the smaller of n1 and n0 goes to R6
    SUBCC   R5,  R4, R5

    CMP     R6,  #198          ;// blank the start point if it exceeds the upper bound R6 > 198
    IT      HI
    BXHI    LR
    ADDS    R4,  R5, R6
    CMP     R4,  #198          ;// limit the end point if it exceeds the upper bound R6 > 198
    IT      HI
    RSBHI   R5,  R6, #198
    BGT     Analog2

    CMP     R4,  #1            ;// blank the end point if it exceeds the lower bound R4 <= 1
    IT      LS
    BXLS    LR
    CMP     R6,  #2            ;// limit the start point if it exceeds the lower bound R6 <= 2
    ITTT    LS
    MOVLS   R6,  #2
    SUBLS   R5,  R4, #2
    BLS     Analog2

    CMP     R5,  #0            ;// thicken the horizontal line
    ITT     EQ
    SUBEQ   R6,  R6, #1
    ADDEQ   R5,  R5, #2

Analog2
    CMP     R5,  #20           ;// select the color
    IT      GE
    ADDGE   R3,  R3, #18       ;// select the low brightness color group
    LDRH    R3,  [R0, R3]

    LSL     R6,  R6, #1
    ADD     R6,  R0, R6        ;// determine the display position
Align00    
Analog3
    STRH    R3,  [R6], #2      ;// draw the waveform point
    SUBS    R5,  R5, #1
    BCS     Analog3
    BX      LR
;//=============================================================================
; Cursor_4(R1:pTab, R2:Col)// draw the cursor end points in the outer edge column  Used: R3-R8
;//=============================================================================
    NOP.W
Cursor_4
    MOVS    R3,  #P_TAB+6*2    ;// items 6~8 are vertical cursors
Cursor40
    MOV     R4,  R0
    LDRH    R5,  [R0, R3]      ;// get the blanking flag of this cursor variable
    TST     R5,  #D_HID
    BNE     Cursor49           ;// jump if the cursor is blanked
Cursor41
    ADDS    R3,  R3, #9*2
    LDRH    R5,  [R0, R3]      ;// get the display position of this cursor variable
    ADDS    R3,  R3, #9*2
    LDRH    R6,  [R0, R3]      ;// get the display color of this cursor variable
    SUBS    R3,  R3, #18*2     ;// restore the variable table pointer

    SUBS    R8,  R5, #2
    CMP     R2,  R8            ;// draw the cursor end point on the left outer edge row
    BNE     Cursor42
    STRH    R6,  [R4]          ;// draw the bottom left outer edge
    ADDS    R4,  R4, #404
    STRH    R6,  [R4]          ;// draw the top left outer edge
    B       Cursor49
Cursor42
    ADDS    R8,  R8, #1
    CMP     R2,  R8            ;// draw the cursor end point on the left edge line row
    BNE     Cursor43
    STRH    R6,  [R4], #2      ;// draw the bottom left outer edge
    STRH    R6,  [R4]          ;// draw the bottom left edge line
    ADDS    R4,  R4, #400
    STRH    R6,  [R4], #2      ;// draw the top left edge line
    STRH    R6,  [R4]          ;// draw the top left outer edge
    B       Cursor49
Cursor43
    ADDS    R8,  R8, #1
    CMP     R2,  R8            ;// draw cursor end points, draw cursor lines
    BNE     Cursor45
    STRH    R6,  [R4], #2      ;// draw the bottom outer edge line
    STRH    R6,  [R4], #2      ;// draw the bottom edge line
    STRH    R6,  [R4]          ;// draw the bottom inner edge line
    ADDS    R4,  R4, #396
    STRH    R6,  [R4], #2      ;// draw the top inner edge line
    STRH    R6,  [R4], #2      ;// draw the top edge line
    STRH    R6,  [R4]          ;// draw the top outer edge line

    LDRH    R5,  [R0, R3]      ;// get the blanking flag of this cursor variable
    TST     R5,  #2
    BNE     Cursor45           ;// jump if the cursor line is blanked
    MOVS    R4,  R0
    ADDS    R7,  R4, #400
Align01    
Cursor44
    STRH    R6,  [R4], #8      ;// draw cursor lines
    CMP     R7,  R4
    BCS     Cursor44
    B       Cursor49
Cursor45
    ADDS    R8,  R8, #1
    CMP     R2,  R8            ;// draw the cursor end point on the right edge line row
    BNE     Cursor46
    STRH    R6,  [R4], #2      ;// draw the bottom right outer edge
    STRH    R6,  [R4]          ;// draw the bottom right edge line
    ADDS    R4,  R4, #400
    STRH    R6,  [R4], #2      ;// draw the top right edge line
    STRH    R6,  [R4]          ;// draw the top right outer edge
    B       Cursor49
Cursor46
    ADDS    R8,  R8, #1
    CMP     R2,  R8            ;// draw the cursor end point on the right outer edge row
    BNE     Cursor49
    STRH    R6,  [R4]          ;// draw the bottom right outer edge
    ADDS    R4,  R4, #404
    STRH    R6,  [R4]          ;// draw the top right outer edge
Cursor49
    ADDS    R3,  R3, #1*2
    CMP     R3,  #P_TAB+9*2    ;//10
    BNE     Cursor40
    BX      LR
;//=============================================================================
; Cursor_3(R1:pTab, R2:Col)// draw cursor lines in the remaining columns  Used: R3-R6
;//=============================================================================
    NOP
Align02    
Cursor_3
    MOVS    R3,  #P_TAB+5*2    ;// items 0~5 are horizontal cursors
    MOVS    R4,  R0
Cursor31
    LDRH    R5,  [R0, R3]      ;// get the blanking flag of this cursor variable
    TST     R5,  #L_HID
    BNE     Cursor32           ;// jump if the cursor line is blanked
    SUBS    R5,  R2, #1
    ANDS    R5,  R5, #3
    BNE     Cursor32           ;// jump if it is a dashed position of the cursor line
    ADDS    R3,  R3, #9*2
    LDRH    R5,  [R0, R3]      ;// get the display position of this cursor variable
    ADDS    R4,  R0, R5
    ADDS    R3,  R3, #9*2
    LDRH    R6,  [R0, R3]      ;// get the display color of this cursor variable
    STRH    R6,  [R4]          ;// draw cursor lines
    SUBS    R3,  R3, #18*2     ;// restore the variable table pointer
Cursor32
    SUBS    R3,  R3, #1*2
    CMP     R3,  #P_TAB     
    BPL     Cursor31           ;// process the next cursor end point
    BX      LR
;//=============================================================================
; Cursor_0(R1:pTab, R2:Col)// draw the cursor end points in the outer edge column  Used: R3-R6
;//=============================================================================
    NOP
Align03
Cursor_0
    MOVS    R3,  #P_TAB+5*2    ;// items 0~5 are horizontal cursors
    MOVS    R4,  R0
Cursor01
    LDRH    R5,  [R0, R3]      ;// get the blanking flag of this cursor variable
    TST     R5,  #1
    BNE     Cursor02           ;// jump if the cursor end point is blanked
    ADDS    R3,  R3, #9*2
    LDRH    R5,  [R0, R3]      ;// get the display position of this cursor variable
    ADDS    R4,  R0, R5
    ADDS    R3,  R3, #9*2
    LDRH    R6,  [R0, R3]      ;// get the display color of this cursor variable
    SUB     R4,  R4, #4
    STRH    R6,  [R4], #2
    STRH    R6,  [R4], #2
    STRH    R6,  [R4], #2      ;// draw the cursor end points in the outer edge column
    STRH    R6,  [R4], #2
    STRH    R6,  [R4], #2
    SUBS    R3,  R3, #18*2     ;// restore the variable table pointer
Cursor02
    SUBS    R3,  R3, #1*2
    CMP     R3,  #P_TAB       
    BPL     Cursor01           ;// process the next cursor end point
    BX      LR
;//=============================================================================
; Cursor_1(R1:pTab, R2:Col)// draw the cursor end points in the edge line column  Used: R3-R6
;//=============================================================================
    NOP.W
Align04
Cursor_1
    MOVS    R3,  #P_TAB+5*2    ;// items 0~5 are horizontal cursors
    MOVS    R4,  R0
Cursor11
    LDRH    R5,  [R0, R3]      ;// get the blanking flag of this cursor variable
    TST     R5,  #1
    BNE     Cursor12           ;// jump if the cursor end point is blanked
    ADDS    R3,  R3, #9*2
    LDRH    R5,  [R0, R3]      ;// get the display position of this cursor variable
    ADDS    R4,  R0, R5
    ADDS    R3,  R3, #9*2
    LDRH    R6,  [R0, R3]      ;// get the display color of this cursor variable
    SUBS    R4,  R4, #2
    STRH    R6,  [R4], #2
    STRH    R6,  [R4], #2      ;// draw the cursor end points in the edge line column
    STRH    R6,  [R4], #2
    SUBS    R3,  R3, #18*2     ;// restore the variable table pointer
Cursor12
    SUBS    R3,  R3, #1*2
    CMP     R3,  #P_TAB     
    BPL     Cursor11           ;// process the next cursor end point
    BX      LR
;//=============================================================================
; Cursor_2(R1:pTab, R2:Col)// draw the cursor end points in the inner edge column  Used: R3-R6
;//=============================================================================
    NOP.W
    NOP.W
    NOP.W
    NOP
Align05
Cursor_2
    MOVS    R3,  #P_TAB+5*2    ;// items 0~5 are horizontal cursors
    MOVS    R4,  R0
Cursor21
    LDRH    R5,  [R0, R3]      ;// get the blanking flag of this cursor variable
    TST     R5,  #1
    BNE     Cursor22           ;// jump if the cursor end point is blanked
    ADDS    R3,  R3, #9*2
    LDRH    R5,  [R0, R3]      ;// get the display position of this cursor variable
    ADDS    R4,  R0, R5
    ADDS    R3,  R3, #9*2
    LDRH    R6,  [R0, R3]      ;// get the display color of this cursor variable
    STRH    R6,  [R4]          ;// draw the cursor end points in the inner edge column
    SUBS    R3,  R3, #18*2     ;// restore the variable table pointer
Cursor22
    SUBS    R3,  R3, #1*2
    CMP     R3,  #P_TAB   
    BPL     Cursor21           ;// process the next cursor end point
    BX      LR
;//=============================================================================
;// R0:pDat, R1:pTab, R2:Col, R3:Var, R4:pBuf, R5:Cnt, R6:Tmp,
;//=============================================================================
; void Fill_Base(R3 = u32 Color)// fill the column buffer with the background color RET: R4=R0+2   Used: R3-R5
;//=============================================================================
    NOP
    EXPORT  Fill_Base
Fill_Base
    MOV.W   R4,  R0
    MOV.W   R5,  #102          ;// 1+202 rows/2 = 404 Bytes in total
Align06    
Fill_Loop_0
    STR     R3,  [R4], #4      ;// after the transfer, add 4 to the pointer
    SUBS    R5,  #1
    BNE     Fill_Loop_0
    ADD     R4,  R0, #2        ;// pointer alignment
    MOV     R3,  #GRID_COLOR   ;// preloaded grid color value
    BX      LR
;//=============================================================================
; Draw_Pop(R0:pWork) // draw the popup window                                  Used: R3-R8
;//=============================================================================
    NOP.W
    NOP.W
    NOP.W
    NOP
Align07
Draw_Pop
    LDRH    R5,  [R0, #PYx2]   ;// get the vertical start position of the popup window
    ADDS    R5,   R0,  R5
    LDRH    R6,  [R0, #PHx2]   ;// get the vertical height of the popup window
    ADD     R7,   R0, #PHx2    ;// HYx2+2 holds the color table pointer CPTR
Pop_Loop
    LDRH    R4,  [R10], #2     ;// get Pop data (2 bytes, 4 points in total)
    ANDS    R3,  R4,  #0x0E
    ITT     NE                 ;// skip if it is transparent color 0
    LDRHNE  R3,  [R7, R3]      ;// look up colors 1~7 in the table
    STRHNE  R3,  [R5]          ;// draw point 1
    ADDS    R5,  R5,  #2
    LSR     R4,  R4,  #4
    ANDS    R3,  R4,  #0x0E
    ITT     NE                 ;// skip if it is transparent color 0
    LDRHNE  R3,  [R7, R3]      ;// look up colors 1~7 in the table
    STRHNE  R3,  [R5]          ;// draw point 2
    ADDS    R5,  R5,  #2
    LSR     R4,  R4,  #4
    ANDS    R3,  R4,  #0x0E
    ITT     NE                 ;// skip if it is transparent color 0
    LDRHNE  R3,  [R7, R3]      ;// look up colors 1~7 in the table
    STRHNE  R3,  [R5]          ;// draw point 3
    ADDS    R5,  R5,  #2
    LSR     R4,  R4,  #4
    ANDS    R3,  R4,  #0x0E
    ITT     NE                 ;// skip if it is transparent color 0
    LDRHNE  R3,  [R7, R3]      ;// look up colors 1~7 in the table
    STRHNE  R3,  [R5]          ;// draw point 4
    ADDS    R5,  R5, #2
    SUBS    R6,  R6, #8
    BNE     Pop_Loop
    BX      LR                 ;// this column is done
    NOP
;//=============================================================================
; void Buld_0(R4 = u16* pCol)   // build the background data of the outer edge column buffer Used: R3-R5
;//=============================================================================
Buld_0
    MOV     R3,  #BACKGROUND   ;// background color
    B       Fill_Base
;//=============================================================================
; void Buld_2(R4 = u16* pCol)   // build the background data of the in-grid column buffer Used: R3-R6
;//=============================================================================
Buld_2
    MOV     R6,  LR
    MOV     R3,  #BACKGROUND   ;// background color
    BL      Fill_Base
    STRH    R3,  [R4, #400]    ;// top edge line
    STRH    R3,  [R4]          ;// bottom edge line
    BX      R6
;//=============================================================================
; void Buld_4(R4 = u16* pCol)   // build the background data of the grid line column buffer
;//=============================================================================
    NOP.W
    NOP
Buld_4
    MOV     R6,  LR
    MOV     R3,  #BACKGROUND   ;// background color
    BL      Fill_Base
    MOVS    R5,  #41           ;// 41 points  P_TAB
Align08    
Loop7
    STRH    R3, [R4], #5*2     ;// draw a grid point every 5 rows
    SUBS    R5,  R5,  #1
    BNE     Loop7
    BX      R6
;//=============================================================================
; void Buld_3(R4 = u16* pCol)   // build the background data of the grid point column buffer Used: R3-R6
;//=============================================================================
    NOP.W
    NOP.W
    NOP
Buld_3
    MOV     R6,  LR
    MOV     R3,  #BACKGROUND   ;// background color
    BL      Fill_Base
    MOVS    R5,  #9            ;// 9 grid points
Align09    
Loop3
    STRH    R3, [R4], #50      ;// draw a grid point every 25 rows
    SUBS    R5,  R5,  #1
    BNE     Loop3
    BX      R6
;//=============================================================================
; void Buld_1(R4 = u16* pCol)   // build the background data of the edge line column buffer Used: R3-R6
;//=============================================================================
Buld_1
    MOV     R6,  LR
    MOV.W   R3,  #GRID_COLOR
    MOVT    R3,  #GRID_COLOR   ;// to improve transfer efficiency, take the 32 bits grid line color
    BL      Fill_Base          ;// RET: R4=R0+2
    MOV     R3,  #BACKGROUND   ;// background color
    STRH    R3,  [R4, #402]            
    STRH    R3,  [R4, #-2]     ;// blank space outside the bottom edge line
    BX      R6
;//=============================================================================
; void __Mem32Fill(u32* pMem, u32 Data, u32 n)
;//=============================================================================
    NOP.W
    NOP.W
    NOP
    EXPORT  __Mem32Fill
Align10    
__Mem32Fill
    STR     R1, [R0], #4
    SUBS    R2, R2, #1  
    BNE     __Mem32Fill  
    BX      LR         
;//=============================================================================
; void Send_LCD(u16* pBuf, u16 Row) // send one column of buffer data to the LCD     Used: R3-R8
;//=============================================================================
    NOP.W
    NOP
    EXPORT  Send_LCD
Send_LCD
    MOVS    R5,  R0
    PUSH    {R0-R3, LR}
    LDRH    R1, [R0, #M_Y0]
    LDRH    R0, [R0, #M_X0]
    ADDS    R0,  R0, R2
    BL      __SetPosi
    MOVS    R0, #0x0800
    MOVT    R0, #0x4800        ;// Port C Base 0x48000800
    MOVS    R1, #WR 
    MOVS    R2, #203           ;// 1+202
Align11    
Loop9    
    LDRH    R3, [R5], #2
    STRH    R3, [R0,  #0x814]  ;// Port E ODR
    STRH    R1, [R0,  #0x028]  ;// Port C BRR
    SUBS    R2,  R2,  #1  
    STRH    R1, [R0,  #0x018]  ;// Port C BSRR
    BNE     Loop9
    POP     {R0-R3, PC}
;//=============================================================================
   END

;******************************* END OF FILE ***********************************


