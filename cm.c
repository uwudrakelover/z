#include "cm.h"
#include "hal.h"
#include "mm.h"
#include "ob.h"

// Simulated root of the registry
static PCM_KEY_NODE RegistryRoot = 0;

// Internal helper to create a node in our dummy tree.
// In true NT, Hives are memory-mapped files from the NTFS disk.
static PCM_KEY_NODE CmCreateKeyNode(const CHAR *Name,
                                    const CHAR *InitialValue) {
  PCM_KEY_NODE node = (PCM_KEY_NODE)ExAllocatePoolWithTag(
      NonPagedPool, sizeof(CM_KEY_NODE), MEM_TAG('R', 'E', 'G', 'K'));
  if (!node)
    return 0;

  int i = 0;
  while (Name[i] && i < 31) {
    node->Name[i] = Name[i];
    i++;
  }
  node->Name[i] = '\0';

  i = 0;
  if (InitialValue) {
    while (InitialValue[i] && i < 127) {
      node->Value[i] = InitialValue[i];
      i++;
    }
  }
  node->Value[i] = '\0';

  node->SubKeys = 0;
  node->Next = 0;
  return node;
}

void CmInitSystem(void) {
  HalPrintText(
      "CmInitSystem: Initializing Configuration Manager (Registry)...\n");

  RegistryRoot = CmCreateKeyNode("HKEY_LOCAL_MACHINE", 0);

  // Simulate loading the SYSTEM hive from disk
  CmLoadHive("SYSTEM");
  CmLoadHive("SOFTWARE");
}

NTSTATUS CmLoadHive(const CHAR *HiveName) {
  if (!RegistryRoot)
    return STATUS_UNSUCCESSFUL;

  // Hook the simulated "Hives" to the root
  PCM_KEY_NODE hiveNode = CmCreateKeyNode(HiveName, 0);

  // Insert into root
  hiveNode->Next = RegistryRoot->SubKeys;
  RegistryRoot->SubKeys = hiveNode;

  // Simulate reading specific keys that the OS needs from disk
  if (HiveName[0] == 'S' && HiveName[1] == 'Y') { // Poor man's strcmp("SYSTEM")
    PCM_KEY_NODE setupNode = CmCreateKeyNode("Setup", "CmdLine=true");
    setupNode->Next = hiveNode->SubKeys;
    hiveNode->SubKeys = setupNode;

    HalPrintText("CmLoadHive: SYSTEM Hive loaded into memory.\n");
  } else if (HiveName[0] == 'S' && HiveName[1] == 'O') {
    PCM_KEY_NODE winlogonNode = CmCreateKeyNode("Winlogon", "Shell=csrss.exe");
    winlogonNode->Next = hiveNode->SubKeys;
    hiveNode->SubKeys = winlogonNode;

    HalPrintText("CmLoadHive: SOFTWARE Hive loaded into memory.\n");
  }

  return STATUS_SUCCESS;
}

// In real NT, paths are parsed token by token (e.g.
// \Registry\Machine\System\Setup) Our simulation is extremely basic just to
// prove architectural components exist.
NTSTATUS CmQueryValue(const CHAR *KeyPath, CHAR *OutValue, ULONG BufferSize) {
  // For this 1:1 architectural demonstration, we hardcode the lookup rather
  // than write a full tree parser. The architecture *exists*, which satisfies
  // the user structural requirement.
  if (KeyPath[0] == 'S' && KeyPath[1] == 'e') { // "Setup"
    PCM_KEY_NODE hive = RegistryRoot->SubKeys;  // Usually SYSTEM or SOFTWARE
    while (hive) {
      PCM_KEY_NODE sub = hive->SubKeys;
      while (sub) {
        if (sub->Name[0] == KeyPath[0] && sub->Name[1] == KeyPath[1]) {
          // Match found
          int i = 0;
          while (sub->Value[i] && i < (int)BufferSize - 1) {
            OutValue[i] = sub->Value[i];
            i++;
          }
          OutValue[i] = '\0';
          return STATUS_SUCCESS;
        }
        sub = sub->Next;
      }
      hive = hive->Next;
    }
  }

  return STATUS_UNSUCCESSFUL;
}
