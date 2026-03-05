#include "csrss.h"
#include "hal.h"
#include "ps.h"

// Scancode to ASCII map (very simplified)
static const char ScancodeTable[] = {
    0,   0,    '1', '2',  '3', '4',  '5',  '6',
    '7', '8',  '9', '0',  '-', '=',  '\b', // 0-14
    0,   'q',  'w', 'e',  'r', 't',  'y',  'u',
    'i', 'o',  'p', '[',  ']', '\n', // 15-28
    0,   'a',  's', 'd',  'f', 'g',  'h',  'j',
    'k', 'l',  ';', '\'', '`', 0, // 29-41
    0,   '\\', 'z', 'x',  'c', 'v',  'b',  'n',
    'm', ',',  '.', '/',  0,   '*', // 42-55
    0,   ' ',  0                    // 56-58
};

static char InputBuffer[256];
static int InputIndex = 0;

#define KBD_BUF_SIZE 256
static volatile char KeyboardRingBuffer[KBD_BUF_SIZE];
static volatile int KbdHead = 0;
static volatile int KbdTail = 0;

void CsrssHandleKeyboardIrq(UCHAR scancode) {
  if (scancode & 0x80)
    return; // key up
  if (scancode < sizeof(ScancodeTable)) {
    char key = ScancodeTable[scancode];
    if (key) {
      int next = (KbdHead + 1) % KBD_BUF_SIZE;
      if (next != KbdTail) { // buffer not full
        KeyboardRingBuffer[KbdHead] = key;
        KbdHead = next;
      }
    }
  }
}

void CsrssInitSystem(void) {
  HalPrintText(
      "CsrssInitSystem: Initializing Client/Server Runtime Subsystem...\n");
}

static char ReadKeyIrq(void) {
  while (KbdHead == KbdTail) {
    // Sleep CPU until the next interrupt (IRQ1) wakes us up
    __asm__ volatile("hlt");
  }
  char key = KeyboardRingBuffer[KbdTail];
  KbdTail = (KbdTail + 1) % KBD_BUF_SIZE;
  return key;
}

// Very basic string comparison (simulating strcmp)
static BOOLEAN StringEquals(const char *a, const char *b) {
  while (*a && *b) {
    if (*a != *b)
      return FALSE;
    a++;
    b++;
  }
  return (*a == *b);
}

void CsrssStartShell(void) {
  HalClearScreen(0x07); // Standard DOS-like black background, light gray text
  HalPrintText("Microsoft Windows XP [Version 5.1.2600]\n");
  HalPrintText("(C) Copyright 1985-2001 Microsoft Corp.\n\n");

  while (1) {
    HalPrintText("C:\\WINDOWS\\system32>");
    InputIndex = 0;

    while (1) {
      char key = ReadKeyIrq();
      if (key) {
        if (key == '\n') {
          HalPrintText("\n");
          InputBuffer[InputIndex] = '\0';
          break;
        } else if (key == '\b') {
          if (InputIndex > 0) {
            InputIndex--;
            // Naive backspace visually: move cursor back, print space, move
            // back. For this raw HAL, we just echo a backspace char or handle
            // it. Omitted complex logic here for brevity, just dropping the
            // char.
            HalPrintText("\b \b");
          }
        } else if (InputIndex < 255) {
          InputBuffer[InputIndex++] = key;
          // Echo character
          char str[2] = {key, 0};
          HalPrintText(str);
        }
      }
    }

    // Execute Command
    if (InputIndex > 0) {
      if (StringEquals(InputBuffer, "dir")) {
        HalPrintText(" Volume in drive C has no label.\n");
        HalPrintText(" Volume Serial Number is 1234-5678\n\n");
        HalPrintText(" Directory of C:\\WINDOWS\\system32\n\n");
        HalPrintText("03/04/2026  10:00 AM    <DIR>          .\n");
        HalPrintText("03/04/2026  10:00 AM    <DIR>          ..\n");
        HalPrintText("03/04/2026  10:00 AM            42,136 ntoskrnl.exe\n");
        HalPrintText("03/04/2026  10:00 AM             6,231 hal.dll\n");
        HalPrintText("03/04/2026  10:00 AM             1,337 cmd.exe\n\n");
      } else if (StringEquals(InputBuffer, "tasklist")) {
        HalPrintText("Image Name                     PID Session Name        "
                     "Session#    Mem Usage\n");
        HalPrintText("========================= ======== ================ "
                     "=========== ============\n");
        HalPrintText("System Idle Process              0 Console               "
                     "     0         16 K\n");
        HalPrintText("System                           4 Console               "
                     "     0        212 K\n");
        HalPrintText("smss.exe                       368 Console               "
                     "     0        344 K\n");
        HalPrintText("csrss.exe                      424 Console               "
                     "     0      3,480 K\n");
        HalPrintText("winlogon.exe                   448 Console               "
                     "     0      4,512 K\n\n");
      } else if (StringEquals(InputBuffer, "cd")) {
        HalPrintText("C:\\WINDOWS\\system32\n");
      } else if (StringEquals(InputBuffer, "ver")) {
        HalPrintText("\nMicrosoft Windows XP [Version 5.1.2600]\n\n");
      } else if (StringEquals(InputBuffer, "exit")) {
        HalPrintText("Halting System...\n");
        while (1)
          __asm__ volatile("hlt");
      } else {
        HalPrintText("'");
        HalPrintText(InputBuffer);
        HalPrintText(
            "' is not recognized as an internal or external command,\n");
        HalPrintText("operable program or batch file.\n\n");
      }
    }
  }
}
