#ifndef _IO_H
#define _IO_H

#include "nt_types.h"
#include "ps.h"

// Standard NT IRP Major Function Codes
#define IRP_MJ_CREATE 0x00
#define IRP_MJ_CLOSE 0x02
#define IRP_MJ_READ 0x03
#define IRP_MJ_WRITE 0x04
#define IRP_MJ_DEVICE_CONTROL 0x0E

// I/O Request Packet (IRP) definition
typedef struct _IRP {
  USHORT Size;
  UCHAR MajorFunction;
  UCHAR MinorFunction;
  PVOID UserBuffer;
  ULONG BufferLength;
  NTSTATUS IoStatus;
} IRP, *PIRP;

// Forward Declarations
struct _DRIVER_OBJECT;
struct _DEVICE_OBJECT;

// Driver Entry Routine Pointer
typedef NTSTATUS (*PDRIVER_INITIALIZE)(struct _DRIVER_OBJECT *DriverObject,
                                       PVOID RegistryPath);
typedef NTSTATUS (*PDRIVER_DISPATCH)(struct _DEVICE_OBJECT *DeviceObject,
                                     PIRP Irp);

// The foundational NT DRIVER_OBJECT
typedef struct _DRIVER_OBJECT {
  PVOID DriverStart;
  ULONG DriverSize;
  PVOID DriverSection;
  PDRIVER_INITIALIZE DriverInit;
  PDRIVER_DISPATCH MajorFunction[28]; // Array of IRP dispatch routines
} DRIVER_OBJECT, *PDRIVER_OBJECT;

// The foundational NT DEVICE_OBJECT (Nodes in the Device Tree)
typedef struct _DEVICE_OBJECT {
  PDRIVER_OBJECT DriverObject;
  struct _DEVICE_OBJECT *NextDevice;
  struct _DEVICE_OBJECT *AttachedDevice;
  PVOID DeviceExtension;
} DEVICE_OBJECT, *PDEVICE_OBJECT;

void IoInitSystem(void);
NTSTATUS IoCreateDevice(PDRIVER_OBJECT DriverObject, ULONG DeviceExtensionSize,
                        PDEVICE_OBJECT *DeviceObject);
PIRP IoAllocateIrp(UCHAR MajorFunction, PVOID Buffer, ULONG BufferLength);
void IoFreeIrp(PIRP Irp);
NTSTATUS IoCallDriver(PDEVICE_OBJECT DeviceObject, PIRP Irp);

#endif // _IO_H
