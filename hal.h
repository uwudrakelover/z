#ifndef _HAL_H
#define _HAL_H

#include "nt_types.h"

// Hardware Abstraction Layer Definitions

// VGA Text Mode Buffer address
#define VGA_MEM_ADDR 0xB8000
#define VGA_COLS 80
#define VGA_ROWS 25

// Standard NT Blue Screen Colors
#define NT_COLOR_BG_BLUE 0x10  // Blue background
#define NT_COLOR_FG_WHITE 0x0F // Bright white foreground
#define NT_DEFAULT_COLOR (NT_COLOR_BG_BLUE | NT_COLOR_FG_WHITE)

// Function prototypes
void HalInitVga(void);
void HalClearScreen(UCHAR color);
void HalPrintText(const CHAR *text);
void HalOutPortByte(USHORT port, UCHAR val);
UCHAR HalInPortByte(USHORT port);

#endif // _HAL_H
