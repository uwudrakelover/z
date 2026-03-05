#ifndef _PS_H
#define _PS_H

#include "nt_types.h"
#include "ob.h"

// Context switch architecture for x86_64
typedef struct _KTRAP_FRAME {
  ULONGLONG r15, r14, r13, r12, r11, r10, r9, r8;
  ULONGLONG rbp, rdi, rsi, rdx, rcx, rbx, rax;
  ULONGLONG rip, cs, rflags, rsp, ss;
} KTRAP_FRAME, *PKTRAP_FRAME;

// Thread State Definitions
typedef enum _THREAD_STATE {
  Initialized,
  Ready,
  Running,
  Standby,
  Terminated,
  Waiting
} THREAD_STATE;

// ETHREAD (Executive Thread Object)
typedef struct _ETHREAD {
  // Dispatcher header would go here in true NT
  PVOID StartAddress;
  PVOID StackBase;
  PVOID StackLimit;
  PVOID KernelStack;
  THREAD_STATE State;
  struct _EPROCESS *Process;
  UINT64 ThreadId;
  struct _ETHREAD *ForwardLink; // Linked list of active threads
} ETHREAD, *PETHREAD;

// EPROCESS (Executive Process Object)
typedef struct _EPROCESS {
  UINT64 ProcessId;
  PVOID DirectoryTableBase; // CR3 (Page Directory base)
  CHAR ImageFileName[16];   // e.g., "csrss.exe"
  PETHREAD ThreadListHead;
  struct _EPROCESS *ForwardLink; // Linked list of active processes
} EPROCESS, *PEPROCESS;

// Function Prototypes
void PsInitSystem(void);
NTSTATUS PsCreateSystemThread(PETHREAD *ThreadHandle, PVOID StartRoutine,
                              PVOID StartContext);
void PsHandleTimerInterrupt(PVOID *rsp);

#endif // _PS_H
