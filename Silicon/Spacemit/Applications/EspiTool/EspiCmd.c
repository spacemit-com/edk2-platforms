/** @file
 *  SpacemiT eSPI / EC tool for UEFI Shell (ectool).
 *
 *  Subcommand names follow the U-Boot crosec convention where applicable.
 *
 *  Copyright (c) 2026, SpacemiT Co., Ltd. All rights reserved.
 *  SPDX-License-Identifier: BSD-2-Clause-Patent
 **/

#include <PiDxe.h>
#include <Library/BaseLib.h>
#include <Library/BaseMemoryLib.h>
#include <Library/DebugLib.h>
#include <Library/HiiLib.h>
#include <Library/MemoryAllocationLib.h>
#include <Library/PcdLib.h>
#include <Library/ShellCommandLib.h>
#include <Library/ShellLib.h>
#include <Library/UefiBootServicesTableLib.h>
#include <Library/UefiLib.h>
#include <Library/SpacemitEcLib.h>
#include <Protocol/Espi.h>

CONST CHAR16  gShellEctoolFileName[] = L"ShellCommand";
EFI_HANDLE    gShellEctoolHiiHandle  = NULL;

STATIC CONST SHELL_PARAM_ITEM  mEctoolParamList[] = {
  { L"-?", TypeFlag },
  { L"-h", TypeFlag },
  { NULL,  TypeMax  }
};

extern unsigned char  UefiShellEctoolLibStrings[];

CONST CHAR16 *EFIAPI
ShellCommandGetManFileNameEctool (
  VOID
  );

STATIC CONST CHAR16 *CONST  mFreqStr[] = {
  L"20MHz", L"25MHz", L"33MHz", L"50MHz", L"66MHz", L"?", L"?", L"?"
};
STATIC CONST CHAR16 *CONST  mIoStr[] = { L"single", L"dual", L"quad", L"?" };

STATIC
BOOLEAN
ParseUintn (
  IN  CONST CHAR16  *String,
  OUT UINTN         *Value
  )
{
  RETURN_STATUS  Status;
  CHAR16         *End;

  if ((String == NULL) || (Value == NULL) || (String[0] == L'\0')) {
    return FALSE;
  }

  End = NULL;
  if ((StrnCmp (String, L"0x", 2) == 0) ||
      (StrnCmp (String, L"0X", 2) == 0))
  {
    if (String[2] == L'\0') {
      return FALSE;
    }

    Status = StrHexToUintnS (String, &End, Value);
  } else {
    Status = StrDecimalToUintnS (String, &End, Value);
  }

  return !RETURN_ERROR (Status) && (End != NULL) && (*End == L'\0');
}

STATIC VOID
PrintUsage (
  VOID
  )
{
  Print (L"Usage:\r\n");
  Print (L"  ectool version                       EC firmware version\r\n");
  Print (L"  ectool ioread  <port>                read byte from eSPI IO window\r\n");
  Print (L"  ectool iowrite <port> <val>           write byte to eSPI IO window\r\n");
  Print (L"  ectool ecstatus                      EC_SC (0x66) decode\r\n");
  Print (L"  ectool ecread  <offset> <length>     read EC RAM bytes, hex dump\r\n");
  Print (L"  ectool ecwrite <offset> <b0> [b1...] write bytes to EC RAM\r\n");
  Print (L"  ectool caps                          eSPI slave capabilities\r\n");
}

/* version / ecquery ------------------------------------------------------- */
STATIC SHELL_STATUS
CmdVersion (
  VOID
  )
{
  EFI_STATUS  Status;
  UINT8       Major;
  UINT8       Minor;

  //
  // Read the EC version via the OEM ACPI command 0x90 ("Get EC Version").
  // This is serviced by the EC directly and does not depend on ACPI-mode /
  // OpRegion having been populated, unlike RD_EC(0x00).
  //
  Print (L"[ectool] version: sending ACPI cmd 0x90 (Get EC Version)...\r\n");
  Status = SpacemitEcGetVersion (&Major, &Minor);
  if (EFI_ERROR (Status)) {
    Print (L"EcGetVersion failed: %r\r\n", Status);
    return SHELL_ABORTED;
  }

  Print (L"EC version: V%02x.%02x\r\n", Major, Minor);
  return SHELL_SUCCESS;
}

/* ioread / iowrite --------------------------------------------------------- */
STATIC SHELL_STATUS
CmdIoRead (
  IN CONST CHAR16  *PortStr
  )
{
  EFI_STATUS              Status;
  SPACEMIT_ESPI_PROTOCOL  *Espi;
  UINTN                   Port;
  UINT8                   Val;

  if (!ParseUintn (PortStr, &Port) || (Port > MAX_UINT16)) {
    Print (L"port must be a decimal or 0x-prefixed value from 0 to 0xffff\r\n");
    return SHELL_INVALID_PARAMETER;
  }

  Status = gBS->LocateProtocol (&gSpacemitEspiProtocolGuid, NULL, (VOID **)&Espi);
  if (EFI_ERROR (Status)) {
    Print (L"eSPI protocol not found\r\n");
    return SHELL_NOT_FOUND;
  }

  Status = Espi->IoRead8 (Espi, (UINT16)Port, &Val);
  if (EFI_ERROR (Status)) {
    Print (L"IoRead8 failed: %r\r\n", Status);
    return SHELL_ABORTED;
  }

  Print (L"IO[0x%04x] = 0x%02x\r\n", (UINT16)Port, Val);
  return SHELL_SUCCESS;
}

STATIC SHELL_STATUS
CmdIoWrite (
  IN CONST CHAR16  *PortStr,
  IN CONST CHAR16  *ValStr
  )
{
  EFI_STATUS              Status;
  SPACEMIT_ESPI_PROTOCOL  *Espi;
  UINTN                   Port;
  UINTN                   Val;

  if (!ParseUintn (PortStr, &Port) || (Port > MAX_UINT16)) {
    Print (L"port must be a decimal or 0x-prefixed value from 0 to 0xffff\r\n");
    return SHELL_INVALID_PARAMETER;
  }

  if (!ParseUintn (ValStr, &Val) || (Val > MAX_UINT8)) {
    Print (L"value must be a decimal or 0x-prefixed value from 0 to 0xff\r\n");
    return SHELL_INVALID_PARAMETER;
  }

  Status = gBS->LocateProtocol (&gSpacemitEspiProtocolGuid, NULL, (VOID **)&Espi);
  if (EFI_ERROR (Status)) {
    Print (L"eSPI protocol not found\r\n");
    return SHELL_NOT_FOUND;
  }

  Status = Espi->IoWrite8 (Espi, (UINT16)Port, (UINT8)Val);
  if (EFI_ERROR (Status)) {
    Print (L"IoWrite8 failed: %r\r\n", Status);
    return SHELL_ABORTED;
  }

  Print (L"IO[0x%04x] <- 0x%02x  OK\r\n", (UINT16)Port, (UINT8)Val);
  return SHELL_SUCCESS;
}

/* ecstatus / ecread / ecwrite --------------------------------------------- */
STATIC SHELL_STATUS
CmdEcStatus (
  VOID
  )
{
  EFI_STATUS  Status;
  UINT8       EcSc;

  Status = SpacemitEcGetStatus (&EcSc);
  if (EFI_ERROR (Status)) {
    Print (L"EcGetStatus failed: %r\r\n", Status);
    return SHELL_ABORTED;
  }

  Print (
    L"EC_SC (0x66) = 0x%02x  [OBF=%d IBF=%d BURST=%d SCI_EVT=%d]\r\n",
    EcSc,
    (EcSc>>0)&1,
    (EcSc>>1)&1,
    (EcSc>>4)&1,
    (EcSc>>5)&1
    );
  return SHELL_SUCCESS;
}

STATIC SHELL_STATUS
CmdEcRead (
  IN CONST CHAR16  *OffsetStr,
  IN CONST CHAR16  *LenStr
  )
{
  EFI_STATUS  Status;
  UINTN       Offset;
  UINTN       Length;
  UINT8       Buf[256];
  UINTN       i;
  UINTN       Row;
  UINTN       Col;
  UINTN       RowLen;

  if (!ParseUintn (OffsetStr, &Offset) || (Offset > MAX_UINT8)) {
    Print (L"offset must be a decimal or 0x-prefixed value from 0 to 0xff\r\n");
    return SHELL_INVALID_PARAMETER;
  }

  if (!ParseUintn (LenStr, &Length)) {
    Print (L"length must be a decimal or 0x-prefixed value\r\n");
    return SHELL_INVALID_PARAMETER;
  }

  if ((Length == 0) || (Length > 256)) {
    Print (L"length must be 1-256\r\n");
    return SHELL_INVALID_PARAMETER;
  }

  if ((Offset + Length) > 256) {
    Print (L"offset+length exceeds EC RAM\r\n");
    return SHELL_INVALID_PARAMETER;
  }

  //
  // Read bytes sequentially using RD_EC (0x80). The eSPI PC-channel I/O
  // transactions are always 1 byte wide here; the driver handles the
  // 1/2/4-byte eSPI framing internally for each EcRead call.
  //
  for (i = 0; i < Length; i++) {
    Status = SpacemitEcRead ((UINT8)(Offset + i), &Buf[i]);
    if (EFI_ERROR (Status)) {
      Print (L"EcRead(0x%02x) failed: %r\r\n", (UINT8)(Offset + i), Status);
      return SHELL_ABORTED;
    }
  }

  // Hex dump: 16 bytes per row.
  for (Row = 0; Row < Length; Row += 16) {
    RowLen = (Length - Row < 16) ? (Length - Row) : 16;
    Print (L"  %02x:", (UINT8)(Offset + Row));
    for (Col = 0; Col < RowLen; Col++) {
      if (Col == 8) {
        Print (L" ");
      }

      Print (L" %02x", Buf[Row + Col]);
    }

    for (Col = RowLen; Col < 16; Col++) {
      if (Col == 8) {
        Print (L" ");
      }

      Print (L"   ");
    }

    Print (L"  |");
    for (Col = 0; Col < RowLen; Col++) {
      UINT8  c = Buf[Row + Col];
      Print (L"%c", ((c >= 0x20) && (c < 0x7F)) ? (CHAR16)c : L'.');
    }

    Print (L"|\r\n");
  }

  return SHELL_SUCCESS;
}

STATIC SHELL_STATUS
CmdEcWrite (
  IN LIST_ENTRY  *Package
  )
{
  EFI_STATUS    Status;
  CONST CHAR16  *OffsetStr;
  CONST CHAR16  *ByteStr;
  UINT8         Bytes[256];
  UINTN         Offset;
  UINTN         ByteVal;
  UINTN         Idx;
  UINTN         Count;

  OffsetStr = ShellCommandLineGetRawValue (Package, 2);
  if (!ParseUintn (OffsetStr, &Offset) || (Offset > MAX_UINT8)) {
    Print (L"offset must be a decimal or 0x-prefixed value from 0 to 0xff\r\n");
    return SHELL_INVALID_PARAMETER;
  }

  Count = 0;
  for (Idx = 3; ; Idx++) {
    ByteStr = ShellCommandLineGetRawValue (Package, Idx);
    if (ByteStr == NULL) {
      break;
    }

    if (!ParseUintn (ByteStr, &ByteVal) || (ByteVal > MAX_UINT8)) {
      Print (L"byte value out of range at arg %u\r\n", (UINT32)(Idx - 2));
      return SHELL_INVALID_PARAMETER;
    }

    if ((Offset + Count) > 0xFF) {
      Print (L"write exceeds EC RAM boundary\r\n");
      return SHELL_INVALID_PARAMETER;
    }

    Bytes[Count++] = (UINT8)ByteVal;
  }

  if (Count == 0) {
    Print (L"ecwrite requires at least one byte value\r\n");
    return SHELL_INVALID_PARAMETER;
  }

  // Do not touch EC RAM until every argument and the complete range is valid.
  for (Idx = 0; Idx < Count; Idx++) {
    Status = SpacemitEcWrite ((UINT8)(Offset + Idx), Bytes[Idx]);
    if (EFI_ERROR (Status)) {
      Print (L"EcWrite(0x%02x) failed: %r\r\n", (UINT8)(Offset + Idx), Status);
      return SHELL_ABORTED;
    }
  }

  Print (L"written %u byte(s) at EC[0x%02x]\r\n", (UINT32)Count, (UINT8)Offset);
  return SHELL_SUCCESS;
}

/* caps -------------------------------------------------------------------- */
STATIC SHELL_STATUS
CmdCaps (
  VOID
  )
{
  EFI_STATUS              Status;
  SPACEMIT_ESPI_PROTOCOL  *Espi;
  UINT32                  Caps;

  Status = gBS->LocateProtocol (&gSpacemitEspiProtocolGuid, NULL, (VOID **)&Espi);
  if (EFI_ERROR (Status)) {
    Print (L"eSPI protocol not found (%r)\r\n", Status);
    return SHELL_NOT_FOUND;
  }

  Status = Espi->GetSlaveCaps (Espi, &Caps);
  if (EFI_ERROR (Status)) {
    Print (L"eSPI slave capabilities unavailable (%r)\r\n", Status);
    return SHELL_ABORTED;
  }

  Print (L"Slave caps raw  : 0x%08x\r\n", Caps);

  Print (L"CRC support     : %s\r\n", (Caps>>31)&1 ? L"yes" : L"no");
  Print (L"IO mode sel/sup : %s / %s\r\n", mIoStr[(Caps>>26)&3], mIoStr[(Caps>>24)&3]);
  Print (L"Op freq sel/sup : %s / %s\r\n", mFreqStr[(Caps>>20)&7], mFreqStr[(Caps>>16)&7]);
  Print (
    L"Channels        : PR=%d VW=%d OOB=%d Flash=%d\r\n",
    Caps&1,
    (Caps>>1)&1,
    (Caps>>2)&1,
    (Caps>>3)&1
    );
  return SHELL_SUCCESS;
}

/* dispatcher -------------------------------------------------------------- */
STATIC SHELL_STATUS EFIAPI
ShellCommandRunEctool (
  IN EFI_HANDLE        ImageHandle,
  IN EFI_SYSTEM_TABLE  *SystemTable
  )
{
  LIST_ENTRY    *Package;
  CHAR16        *ProblemParam;
  CONST CHAR16  *Cmd;
  EFI_STATUS    Status;
  SHELL_STATUS  Result;

  Package      = NULL;
  ProblemParam = NULL;
  Status       = ShellCommandLineParse (mEctoolParamList, &Package, &ProblemParam, TRUE);
  if (EFI_ERROR (Status)) {
    if (ProblemParam != NULL) {
      Print (L"Parameter error: %s\r\n", ProblemParam);
      FreePool (ProblemParam);
    } else {
      Print (L"Parameter error\r\n");
    }

    if (Package != NULL) {
      ShellCommandLineFreeVarList (Package);
    }

    return SHELL_INVALID_PARAMETER;
  }

  if (ShellCommandLineGetFlag (Package, L"-?")) {
    ShellPrintHiiEx (
      -1,
      -1,
      NULL,
      STRING_TOKEN (STR_GET_HELP_ECTOOL),
      gShellEctoolHiiHandle
      );
    ShellCommandLineFreeVarList (Package);
    return SHELL_SUCCESS;
  }

  if (ShellCommandLineGetFlag (Package, L"-h")) {
    PrintUsage ();
    ShellCommandLineFreeVarList (Package);
    return SHELL_SUCCESS;
  }

  Cmd = ShellCommandLineGetRawValue (Package, 1);
  if (Cmd == NULL) {
    PrintUsage ();
    ShellCommandLineFreeVarList (Package);
    return SHELL_INVALID_PARAMETER;
  }

  if ((((StrCmp (Cmd, L"version") == 0) ||
        (StrCmp (Cmd, L"ecstatus") == 0) ||
        (StrCmp (Cmd, L"caps") == 0)) &&
       (ShellCommandLineGetRawValue (Package, 2) != NULL)) ||
      ((StrCmp (Cmd, L"ioread") == 0) &&
       (ShellCommandLineGetRawValue (Package, 3) != NULL)) ||
      (((StrCmp (Cmd, L"iowrite") == 0) ||
        (StrCmp (Cmd, L"ecread") == 0)) &&
       (ShellCommandLineGetRawValue (Package, 4) != NULL)))
  {
    Print (L"Unexpected extra argument for %s\r\n", Cmd);
    ShellCommandLineFreeVarList (Package);
    return SHELL_INVALID_PARAMETER;
  }

  if (StrCmp (Cmd, L"version")    == 0) {
    Result = CmdVersion ();
  } else if (StrCmp (Cmd, L"ioread")     == 0) {
    Result = CmdIoRead (ShellCommandLineGetRawValue (Package, 2));
  } else if (StrCmp (Cmd, L"iowrite")    == 0) {
    Result = CmdIoWrite (ShellCommandLineGetRawValue (Package, 2), ShellCommandLineGetRawValue (Package, 3));
  } else if (StrCmp (Cmd, L"ecstatus")   == 0) {
    Result = CmdEcStatus ();
  } else if (StrCmp (Cmd, L"ecread")     == 0) {
    Result = CmdEcRead (ShellCommandLineGetRawValue (Package, 2), ShellCommandLineGetRawValue (Package, 3));
  } else if (StrCmp (Cmd, L"ecwrite")    == 0) {
    Result = CmdEcWrite (Package);
  } else if (StrCmp (Cmd, L"caps")       == 0) {
    Result = CmdCaps ();
  } else {
    Print (L"Unknown: %s\r\n", Cmd);
    PrintUsage ();
    Result = SHELL_INVALID_PARAMETER;
  }

  ShellCommandLineFreeVarList (Package);
  return Result;
}

/* constructor / destructor / man page ------------------------------------- */
EFI_STATUS EFIAPI
ShellEctoolLibConstructor (
  IN EFI_HANDLE        ImageHandle,
  IN EFI_SYSTEM_TABLE  *SystemTable
  )
{
  RETURN_STATUS  Status;

  if (!PcdGetBool (PcdEspiModeEnable)) {
    return EFI_SUCCESS;
  }

  gShellEctoolHiiHandle = HiiAddPackages (&gShellEctoolHiiGuid, gImageHandle, UefiShellEctoolLibStrings, NULL);
  if (gShellEctoolHiiHandle == NULL) {
    return EFI_DEVICE_ERROR;
  }

  Status = ShellCommandRegisterCommandName (
             L"ectool",
             ShellCommandRunEctool,
             ShellCommandGetManFileNameEctool,
             0,
             L"ectool",
             TRUE,
             gShellEctoolHiiHandle,
             STRING_TOKEN (STR_GET_HELP_ECTOOL)
             );
  if (RETURN_ERROR (Status)) {
    HiiRemovePackages (gShellEctoolHiiHandle);
    gShellEctoolHiiHandle = NULL;
    return (EFI_STATUS)Status;
  }

  return EFI_SUCCESS;
}

EFI_STATUS EFIAPI
ShellEctoolLibDestructor (
  IN EFI_HANDLE        ImageHandle,
  IN EFI_SYSTEM_TABLE  *SystemTable
  )
{
  if (gShellEctoolHiiHandle != NULL) {
    HiiRemovePackages (gShellEctoolHiiHandle);
  }

  return EFI_SUCCESS;
}

CONST CHAR16 *EFIAPI
ShellCommandGetManFileNameEctool (
  VOID
  )
{
  return gShellEctoolFileName;
}
