#include "ps.h"
#include "hal.h"
#include "mm.h"

static PEPROCESS InitialSystemProcess = 0;
static PETHREAD CurrentThread = 0;
static PETHREAD ThreadListHead = 0; // Simple global run queue
static UINT64 NextThreadId = 1;
static UINT64 NextProcessId = 4; // NT PID 4 is classically the System process

void PsInitSystem(void) {
  HalPrintText("PsInitSystem: Initializing Process Manager...\n");

  // Create the "System" process (PID 4) as an Object
  NTSTATUS status = ObCreateObject(ObjectTypeProcess, sizeof(EPROCESS),
                                   (PVOID *)&InitialSystemProcess);
  if (status != STATUS_SUCCESS) {
    HalPrintText("PsInitSystem: Failed to allocate System process object.\n");
    return;
  }

  InitialSystemProcess->ProcessId = NextProcessId;

  // Copy string manually (no string.h)
  const CHAR *name = "System";
  int i = 0;
  while (name[i] && i < 15) {
    InitialSystemProcess->ImageFileName[i] = name[i];
    i++;
  }
  InitialSystemProcess->ImageFileName[i] = '\0';

  HalPrintText("PsInitSystem: System Process created.\n");
}

NTSTATUS PsCreateSystemThread(PETHREAD *ThreadHandle, PVOID StartRoutine,
                              PVOID StartContext) {
  PETHREAD thread;
  NTSTATUS status =
      ObCreateObject(ObjectTypeThread, sizeof(ETHREAD), (PVOID *)&thread);
  if (status != STATUS_SUCCESS)
    return status;

  // Allocate a 4KB Kernel Stack
  thread->StackBase =
      ExAllocatePoolWithTag(NonPagedPool, 4096, MEM_TAG('T', 'S', 't', 'k'));
  thread->StackLimit = (PVOID)((UCHAR *)thread->StackBase + 4096);
  thread->KernelStack = thread->StackLimit; // Top of stack grows down

  // Fake an interrupt frame on the new stack
  PKTRAP_FRAME frame =
      (PKTRAP_FRAME)((UCHAR *)thread->KernelStack - sizeof(KTRAP_FRAME));

  // Zero it out
  for (ULONG i = 0; i < sizeof(KTRAP_FRAME); i++)
    ((UCHAR *)frame)[i] = 0;

  frame->rip = (ULONGLONG)StartRoutine;
  frame->cs = 0x18;      // Kernel Code Segment from CASM
  frame->rflags = 0x202; // Interrupts enabled (IF = 1)
  frame->rsp = (ULONGLONG)thread->KernelStack;
  frame->ss = 0x10; // Kernel Data Segment

  // rdi = Context (System V AMD64 ABI 1st arg)
  frame->rdi = (ULONGLONG)StartContext;

  thread->KernelStack =
      (PVOID)frame; // Update stack pointer to point to our faked frame

  // Insert into global run queue
  thread->ForwardLink = ThreadListHead;
  ThreadListHead = thread;

  // If no current thread, make this the first
  if (!CurrentThread) {
    CurrentThread = thread;
  }

  *ThreadHandle = thread;
  HalPrintText("PsCreateSystemThread: Thread created and scheduled.\n");
  return STATUS_SUCCESS;
}

// Called by the Timer IRQ0 to switch contexts
void PsHandleTimerInterrupt(PVOID *rsp) {
  if (!CurrentThread || !CurrentThread->ForwardLink) {
    return; // Nothing to switch to
  }

  // Save current stack pointer
  CurrentThread->KernelStack = *rsp;

  // Switch to next thread in ring buffer
  CurrentThread = CurrentThread->ForwardLink;
  if (!CurrentThread)
    CurrentThread = ThreadListHead; // Loop around

  // Restore new stack pointer
  *rsp = CurrentThread->KernelStack;
}
