#include "idt.h"
#include "csrss.h"
#include "hal.h"

#include "ps.h"

#define IDT_ENTRIES 256
static IDT_ENTRY Idt[IDT_ENTRIES];
static IDT_POINTER IdtPtr;

// Helper to set an IDT gate
static void SetIdtGate(int Interrupt, PVOID Base, USHORT Selector,
                       UCHAR Flags) {
  ULONGLONG Addr = (ULONGLONG)Base;
  Idt[Interrupt].OffsetLow = (USHORT)(Addr & 0xFFFF);
  Idt[Interrupt].OffsetMid = (USHORT)((Addr >> 16) & 0xFFFF);
  Idt[Interrupt].OffsetHigh = (ULONG)((Addr >> 32) & 0xFFFFFFFF);
  Idt[Interrupt].Selector = Selector;
  Idt[Interrupt].Ist = 0;
  Idt[Interrupt].Flags = Flags;
  Idt[Interrupt].Reserved = 0;
}

// Exception ISR definitions (very basic stubs)
// In a real C environment without a standard library or compiler support for
// interrupts, we usually use assembly stubs to call C functions. For this
// simulation, we use GCC's __attribute__((interrupt)) which is valid for
// x86_64, but requires -mgeneral-regs-only. Let's use a simple stub for the
// Double Fault and Generic fault.

__attribute__((interrupt)) void IsrDoubleFault(void *frame) {
  HalClearScreen(0x1F); // Dark blue / white for BSOD
  HalPrintText("\n*** STOP: 0x0000007F (UNEXPECTED_KERNEL_MODE_TRAP)\n");
  HalPrintText("A problem has been detected and Windows has been shut down to "
               "prevent damage\n");
  HalPrintText("to your computer.\n\n");
  HalPrintText("DOUBLE_FAULT\n\n");
  while (1) {
    __asm__ volatile("cli; hlt");
  }
}

__attribute__((interrupt)) void IsrPageFault(void *frame) {
  HalClearScreen(0x1F);
  HalPrintText("\n*** STOP: 0x00000050 (PAGE_FAULT_IN_NONPAGED_AREA)\n");
  HalPrintText("A problem has been detected and Windows has been shut down to "
               "prevent damage.\n\n");
  while (1) {
    __asm__ volatile("cli; hlt");
  }
}

__attribute__((interrupt)) void IsrGeneralProtectionFault(void *frame) {
  HalClearScreen(0x1F);
  HalPrintText("\n*** STOP: 0x0000008E (KERNEL_MODE_EXCEPTION_NOT_HANDLED)\n");
  HalPrintText("A problem has been detected and Windows has been shut down to "
               "prevent damage.\n\n");
  while (1) {
    __asm__ volatile("cli; hlt");
  }
}

__attribute__((interrupt)) void IsrTimerIrq(void *frame) {
  // Acknowledge PIC immediately
  HalOutPortByte(0x20, 0x20);

  // In a true system, we'd pass the address of the stack pointer so the
  // scheduler can swap it. With GCC attribute((interrupt)), doing an inline
  // manual swap is risky. For the sake of the minimal NT clone, we'll call the
  // scheduler, but acknowledge that a true ring-0 context switch requires an
  // assembly stub to fully save/restore all caller regs.

  PVOID stackPtr = frame;
  PsHandleTimerInterrupt(&stackPtr);
}

__attribute__((interrupt)) void IsrKeyboardIrq(void *frame) {
  UCHAR scancode = HalInPortByte(0x60);

  // Acknowledge PIC immediately
  HalOutPortByte(0x20, 0x20);

  // Push to CSRSS buffer
  CsrssHandleKeyboardIrq(scancode);
}

void HalInitIdt(void) {
  IdtPtr.Limit = sizeof(IDT_ENTRY) * IDT_ENTRIES - 1;
  IdtPtr.Base = (ULONGLONG)&Idt[0];

  // Clear IDT
  for (int i = 0; i < IDT_ENTRIES; i++) {
    SetIdtGate(i, 0, 0, 0);
  }

  // 0x18 is our 64-bit code segment from the CASM GDT
  // 0x8E is Present | Interrupt Gate Type
  SetIdtGate(8, (PVOID)IsrDoubleFault, 0x18, 0x8E);
  SetIdtGate(13, (PVOID)IsrGeneralProtectionFault, 0x18, 0x8E);
  SetIdtGate(14, (PVOID)IsrPageFault, 0x18, 0x8E);
  SetIdtGate(32, (PVOID)IsrTimerIrq, 0x18, 0x8E);    // IRQ 0 mapped to 32
  SetIdtGate(33, (PVOID)IsrKeyboardIrq, 0x18, 0x8E); // IRQ 1 mapped to 33

  __asm__ volatile("lidt %0" : : "m"(IdtPtr));
  HalPrintText("HalInitIdt: Interrupt Descriptor Table configured.\n");
}

void HalInitPic(void) {
  // Remap PIC to 0x20 and 0x28
  HalOutPortByte(0x20, 0x11);
  HalOutPortByte(0xA0, 0x11);
  HalOutPortByte(0x21, 0x20); // Master PIC offset
  HalOutPortByte(0xA1, 0x28); // Slave PIC offset
  HalOutPortByte(0x21, 0x04);
  HalOutPortByte(0xA1, 0x02);
  HalOutPortByte(0x21, 0x01);
  HalOutPortByte(0xA1, 0x01);

  // Mask all interrupts except timer (IRQ 0) and keyboard (IRQ 1)
  HalOutPortByte(0x21, 0xFC);
  HalOutPortByte(0xA1, 0xFF);

  HalPrintText("HalInitPic: Programmable Interrupt Controller remapped.\n");

  // Enable interrupts now that IDT and PIC are set up
  __asm__ volatile("sti");
}
