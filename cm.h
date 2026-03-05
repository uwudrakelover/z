#ifndef _CM_H
#define _CM_H

#include "nt_types.h"
#include "ob.h" // A registry key is an Object

// Hive definitions (very simplified representation of an NT Hive)
typedef struct _CM_KEY_NODE {
  CHAR Name[32];
  CHAR Value[128]; // Store string values for simplicity
  struct _CM_KEY_NODE *SubKeys;
  struct _CM_KEY_NODE *Next;
} CM_KEY_NODE, *PCM_KEY_NODE;

void CmInitSystem(void);
NTSTATUS CmLoadHive(const CHAR *HiveName);
NTSTATUS CmQueryValue(const CHAR *KeyPath, CHAR *OutValue, ULONG BufferSize);

#endif // _CM_H
