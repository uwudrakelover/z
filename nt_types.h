#ifndef _NT_TYPES_H
#define _NT_TYPES_H

// Core Windows NT Data Types (100% Freestanding, NO standard libraries)
typedef unsigned char UINT8;
typedef unsigned short UINT16;
typedef unsigned int UINT32;
typedef unsigned long long UINT64;

typedef signed char INT8;
typedef signed short INT16;
typedef signed int INT32;
typedef signed long long INT64;

typedef UINT8 UCHAR;
typedef UINT16 USHORT;
typedef UINT32 ULONG;
typedef UINT64 ULONGLONG;
typedef UINT64 ULONG_PTR;

typedef char CHAR;
typedef short SHORT;
typedef int LONG;
typedef long long LONGLONG;

typedef UINT8 BOOLEAN;
#define TRUE 1
#define FALSE 0

typedef void *PVOID;
typedef ULONG NTSTATUS;

// Common NT status codes
#define STATUS_SUCCESS 0x00000000
#define STATUS_UNSUCCESSFUL 0xC0000001
#define STATUS_NOT_IMPLEMENTED 0xC0000002
#define STATUS_INVALID_PARAMETER 0xC000000D

#endif // _NT_TYPES_H
