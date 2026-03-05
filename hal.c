#include "hal.h"

static USHORT *VgaBuffer;
static int CursorX = 0;
static int CursorY = 0;

void HalInitVga(void) {
  // In 64-bit mode mapped by the bootloader, physical 0xB8000 is directly
  // accessible via identity mapping.
  VgaBuffer = (USHORT *)0xB8000;
  CursorX = 0;
  CursorY = 0;
}

void HalClearScreen(UCHAR color) {
  for (int i = 0; i < VGA_COLS * VGA_ROWS; i++) {
    // Character is space (0x20)
    VgaBuffer[i] = (USHORT)((color << 8) | 0x20);
  }
  CursorX = 0;
  CursorY = 0;
}

void HalPrintText(const CHAR *text) {
  UCHAR color = NT_DEFAULT_COLOR;

  while (*text) {
    if (*text == '\n') {
      CursorX = 0;
      CursorY++;
    } else if (*text == '\r') {
      CursorX = 0;
    } else {
      VgaBuffer[CursorY * VGA_COLS + CursorX] = (USHORT)((color << 8) | *text);
      CursorX++;
    }

    if (CursorX >= VGA_COLS) {
      CursorX = 0;
      CursorY++;
    }

    // Simple scrolling (wraps to top for now)
    if (CursorY >= VGA_ROWS) {
      CursorY = 0;
    }

    text++;
  }
}

// Inline assembly for CPU port I/O
void HalOutPortByte(USHORT port, UCHAR val) {
  __asm__ volatile("outb %0, %1" : : "a"(val), "Nd"(port));
}

UCHAR HalInPortByte(USHORT port) {
  UCHAR val;
  __asm__ volatile("inb %1, %0" : "=a"(val) : "Nd"(port));
  return val;
}
