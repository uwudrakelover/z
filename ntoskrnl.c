#include "cm.h"
#include "csrss.h"
#include "hal.h"
#include "idt.h"
#include "io.h"
#include "mm.h"
#include "ob.h"
#include "ps.h"


// We must enforce this function to be at the very top of the compiled binary
// so the CASM bootloader jumps right into it at physical address 0x8000.
// We use a GCC section attribute to ensure the linker puts it first.
void __attribute__((section(".text.entry"))) NtoskrnlEntry(void) {

  HalInitVga();
  HalInitIdt();
  HalInitPic();

  // Clear the screen to a classic Windows NT Setup Blue Screen color
  HalClearScreen(NT_DEFAULT_COLOR);

  // Print a startup message
  HalPrintText("Windows NT Kernel Version 5.1 (Build 2600.x86_64)\n");
  HalPrintText("1 System Processor [1024 MB Memory] Multiprocessor Free.\n");
  HalPrintText("\n");
  HalPrintText("Starting the Executive...\n");
  MmInitSystem();
  CmInitSystem();
  ObInitSystem();
  PsInitSystem();
  IoInitSystem();
  CsrssInitSystem();

  // Transfer control to the user-mode subsystem shell simulation
  CsrssStartShell();

  // Infinite loop representing an idle thread for now
  while (1) {
    __asm__ volatile("hlt");
  }
}
