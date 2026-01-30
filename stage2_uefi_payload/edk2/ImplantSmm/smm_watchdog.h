#ifndef _SMM_WATCHDOG_H_
#define _SMM_WATCHDOG_H_

#include <Uefi.h>

EFI_STATUS
EFIAPI
WatchdogInitialize(VOID);

EFI_STATUS
EFIAPI
WatchdogPeriodicCheck(VOID);

EFI_STATUS
EFIAPI
WatchdogShutdown(VOID);

#endif
