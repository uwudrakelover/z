#include "io.h"
#include "hal.h"
#include "mm.h"

// FAT Driver Stub
static PDRIVER_OBJECT FatDriverObject;
static PDEVICE_OBJECT FatDeviceObject;

static NTSTATUS StubFatDispatch(struct _DEVICE_OBJECT *DeviceObject, PIRP Irp) {
  if (Irp->MajorFunction == IRP_MJ_READ) {
    HalPrintText("StubFatDispatch: Simulating FAT IRP_MJ_READ.\n");
    Irp->IoStatus = STATUS_SUCCESS;
    return STATUS_SUCCESS;
  }
  Irp->IoStatus = STATUS_NOT_IMPLEMENTED;
  return STATUS_NOT_IMPLEMENTED;
}

static NTSTATUS StubFatEntry(PDRIVER_OBJECT DriverObject, PVOID RegistryPath) {
  for (int i = 0; i < 28; i++) {
    DriverObject->MajorFunction[i] = StubFatDispatch;
  }
  return IoCreateDevice(DriverObject, 0, &FatDeviceObject);
}

NTSTATUS IoCreateDevice(PDRIVER_OBJECT DriverObject, ULONG DeviceExtensionSize,
                        PDEVICE_OBJECT *DeviceObject) {
  // In strict NT, this uses ObCreateObject. For our simple HAL, we'll pool
  // allocate it.
  *DeviceObject = (PDEVICE_OBJECT)ExAllocatePoolWithTag(
      NonPagedPool, sizeof(DEVICE_OBJECT) + DeviceExtensionSize,
      MEM_TAG('D', 'e', 'v', 'O'));
  if (!*DeviceObject)
    return STATUS_UNSUCCESSFUL;

  (*DeviceObject)->DriverObject = DriverObject;
  if (DeviceExtensionSize) {
    (*DeviceObject)->DeviceExtension =
        (PVOID)((UCHAR *)(*DeviceObject) + sizeof(DEVICE_OBJECT));
  } else {
    (*DeviceObject)->DeviceExtension = 0;
  }

  return STATUS_SUCCESS;
}

PIRP IoAllocateIrp(UCHAR MajorFunction, PVOID Buffer, ULONG BufferLength) {
  PIRP irp = (PIRP)ExAllocatePoolWithTag(NonPagedPool, sizeof(IRP),
                                         MEM_TAG('I', 'r', 'p', ' '));
  if (irp) {
    irp->MajorFunction = MajorFunction;
    irp->UserBuffer = Buffer;
    irp->BufferLength = BufferLength;
  }
  return irp;
}

void IoFreeIrp(PIRP Irp) {
  ExFreePoolWithTag(Irp, MEM_TAG('I', 'r', 'p', ' '));
}

NTSTATUS IoCallDriver(PDEVICE_OBJECT DeviceObject, PIRP Irp) {
  if (!DeviceObject || !DeviceObject->DriverObject) {
    return STATUS_INVALID_PARAMETER;
  }

  PDRIVER_DISPATCH routine =
      DeviceObject->DriverObject->MajorFunction[Irp->MajorFunction];
  if (routine) {
    return routine(DeviceObject, Irp);
  }

  return STATUS_NOT_IMPLEMENTED;
}

void IoInitSystem(void) {
  HalPrintText("IoInitSystem: Initializing I/O Manager & IRP framework...\n");

  // Spin up the simulated FAT driver
  FatDriverObject = (PDRIVER_OBJECT)ExAllocatePoolWithTag(
      NonPagedPool, sizeof(DRIVER_OBJECT), MEM_TAG('D', 'r', 'v', 'O'));
  StubFatEntry(FatDriverObject, 0);

  // Test the IRP subsystem internally
  PIRP testIrp = IoAllocateIrp(IRP_MJ_READ, 0, 512);
  IoCallDriver(FatDeviceObject, testIrp);
  IoFreeIrp(testIrp);
}
