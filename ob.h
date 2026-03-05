#ifndef _OB_H
#define _OB_H

#include "nt_types.h"

// In a real NT system, handles are integer indices into a per-process handle
// table.
typedef PVOID HANDLE;

// Object Types
typedef enum _OBJECT_TYPE {
  ObjectTypeProcess = 1,
  ObjectTypeThread,
  ObjectTypeFile,
  ObjectTypeKey
} OBJECT_TYPE;

// Represents the NT standard OBJECT_HEADER that precedes every object in memory
typedef struct _OBJECT_HEADER {
  LONG PointerCount; // Reference count
  LONG HandleCount;
  OBJECT_TYPE Type;
  UCHAR Name[32]; // Simplification of POBJECT_NAME_INFORMATION
} OBJECT_HEADER, *POBJECT_HEADER;

// Utility macro to get pointer to the header given the body pointer
#define OBJECT_TO_HEADER(obj)                                                  \
  ((POBJECT_HEADER)((UCHAR *)(obj) - sizeof(OBJECT_HEADER)))
#define HEADER_TO_OBJECT(hdr) ((PVOID)((UCHAR *)(hdr) + sizeof(OBJECT_HEADER)))

void ObInitSystem(void);
NTSTATUS ObCreateObject(OBJECT_TYPE Type, ULONG ObjectBodySize, PVOID *Object);
void ObReferenceObject(PVOID Object);
void ObDereferenceObject(PVOID Object);

// Handle table simulations (global for our simple OS)
NTSTATUS ObInsertObject(PVOID Object, HANDLE *OutHandle);
NTSTATUS ObReferenceObjectByHandle(HANDLE Handle, OBJECT_TYPE ExpectedType,
                                   PVOID *Object);

#endif // _OB_H
