#ifndef _IDT_H
#define _IDT_H

#include "nt_types.h"

// IDT Entry (64-bit Long Mode)
typedef struct _IDT_ENTRY {
  USHORT OffsetLow;
  USHORT Selector;
  UCHAR Ist;   // Interrupt Stack Table offset (0 for now)
  UCHAR Flags; // Type and Attributes
  USHORT OffsetMid;
  ULONG OffsetHigh;
  ULONG Reserved;
} __attribute__((packed)) IDT_ENTRY;

typedef struct _IDT_POINTER {
  USHORT Limit;
  ULONGLONG Base;
} __attribute__((packed)) IDT_POINTER;

void HalInitIdt(void);
void HalInitPic(void);

#endif // _IDT_H
