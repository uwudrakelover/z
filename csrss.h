#ifndef _CSRSS_H
#define _CSRSS_H

#include "nt_types.h"

void CsrssInitSystem(void);
void CsrssStartShell(void);
void CsrssHandleKeyboardIrq(UCHAR scancode);

#endif // _CSRSS_H
