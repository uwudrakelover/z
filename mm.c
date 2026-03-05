#include "mm.h"
#include "hal.h"

// We define a larger, generic bump allocator to replace the one in ps.c
// This is simulating the NonPagedPool.
#define NON_PAGED_POOL_SIZE (1024 * 1024 * 4) // 4 MB

static UCHAR NonPagedPoolMemory[NON_PAGED_POOL_SIZE];
static ULONG CurrentPoolOffset = 0;

void MmInitSystem(void) {
  HalPrintText("MmInitSystem: Initializing Memory Manager...\n");
  CurrentPoolOffset = 0;
  // Real NT would initialize Page Frame Database and Paged/NonPaged pools here
}

PVOID ExAllocatePoolWithTag(POOL_TYPE PoolType, ULONG NumberOfBytes,
                            ULONG Tag) {
  // Basic alignment
  ULONG align = 8;
  ULONG alignedBytes = (NumberOfBytes + align - 1) & ~(align - 1);

  if (CurrentPoolOffset + alignedBytes > NON_PAGED_POOL_SIZE) {
    HalPrintText("ExAllocatePoolWithTag: Out of memory!\n");
    return 0; // NULL
  }

  PVOID ptr = &NonPagedPoolMemory[CurrentPoolOffset];
  CurrentPoolOffset += alignedBytes;

  // Zero out the allocated memory (Optional but safe for our simple OS)
  UCHAR *p = (UCHAR *)ptr;
  for (ULONG i = 0; i < NumberOfBytes; i++) {
    p[i] = 0;
  }

  return ptr;
}

void ExFreePoolWithTag(PVOID P, ULONG Tag) {
  // In our bump allocator, we cannot free memory yet.
  // In a real NT system, this would merge blocks and update the lookaside
  // lists.
}
