#include "ob.h"
#include "hal.h"
#include "mm.h"

// A VERY simplified global handle table.
// In true NT, each EPROCESS has its own HandleTable (EXHANDLE).
#define MAX_HANDLES 1024
static PVOID GlobalHandleTable[MAX_HANDLES];
static ULONG NextHandleIndex = 1; // 0 represents NULL handle

void ObInitSystem(void) {
  HalPrintText("ObInitSystem: Initializing Object Manager...\n");
  for (int i = 0; i < MAX_HANDLES; i++) {
    GlobalHandleTable[i] = 0; // NULL
  }
}

NTSTATUS ObCreateObject(OBJECT_TYPE Type, ULONG ObjectBodySize, PVOID *Object) {
  // Allocate space for Header + Body
  ULONG totalSize = sizeof(OBJECT_HEADER) + ObjectBodySize;

  POBJECT_HEADER header = (POBJECT_HEADER)ExAllocatePoolWithTag(
      NonPagedPool, totalSize, MEM_TAG('O', 'b', 'j', 'T'));
  if (!header) {
    return STATUS_UNSUCCESSFUL;
  }

  header->PointerCount = 1; // Initial reference
  header->HandleCount = 0;
  header->Type = Type;

  *Object = HEADER_TO_OBJECT(header);
  return STATUS_SUCCESS;
}

void ObReferenceObject(PVOID Object) {
  if (!Object)
    return;
  POBJECT_HEADER header = OBJECT_TO_HEADER(Object);
  header->PointerCount++;
}

void ObDereferenceObject(PVOID Object) {
  if (!Object)
    return;
  POBJECT_HEADER header = OBJECT_TO_HEADER(Object);
  header->PointerCount--;

  if (header->PointerCount == 0) {
    // True NT would call the Type object's Delete procedure here
    // and free the memory via ExFreePool.
    ExFreePoolWithTag(header, MEM_TAG('O', 'b', 'j', 'T'));
  }
}

NTSTATUS ObInsertObject(PVOID Object, HANDLE *OutHandle) {
  if (NextHandleIndex >= MAX_HANDLES) {
    return STATUS_UNSUCCESSFUL;
  }

  POBJECT_HEADER header = OBJECT_TO_HEADER(Object);
  header->HandleCount++;
  ObReferenceObject(Object); // A handle holds a reference

  GlobalHandleTable[NextHandleIndex] = Object;
  *OutHandle = (HANDLE)(ULONG_PTR)NextHandleIndex; // Cast index to handle
  NextHandleIndex++;

  return STATUS_SUCCESS;
}

NTSTATUS ObReferenceObjectByHandle(HANDLE Handle, OBJECT_TYPE ExpectedType,
                                   PVOID *Object) {
  ULONG index = (ULONG)(ULONG_PTR)Handle;
  if (index == 0 || index >= MAX_HANDLES) {
    return STATUS_INVALID_PARAMETER;
  }

  PVOID obj = GlobalHandleTable[index];
  if (!obj) {
    return STATUS_INVALID_PARAMETER;
  }

  POBJECT_HEADER header = OBJECT_TO_HEADER(obj);
  if (header->Type != ExpectedType) {
    return STATUS_INVALID_PARAMETER;
  }

  ObReferenceObject(obj);
  *Object = obj;
  return STATUS_SUCCESS;
}
