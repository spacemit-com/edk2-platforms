/** @file
 *
 *  SpacemiT K3 eSPI host controller DXE driver.
 *
 *  Copyright (c) 2026, SpacemiT Co., Ltd. All rights reserved.
 *
 *  SPDX-License-Identifier: BSD-2-Clause-Patent
 *
 **/

#include <Guid/EventGroup.h>
#include <Library/BaseLib.h>
#include <Library/DebugLib.h>
#include <Library/IoLib.h>
#include <Library/MemoryAllocationLib.h>
#include <Library/MemoryManagementLib.h>
#include <Library/PcdLib.h>
#include <Library/TimerLib.h>
#include <Library/UefiBootServicesTableLib.h>
#include <Protocol/ClockCtrl.h>
#include <Protocol/PinCtrl.h>

#include "EspiDxe.h"

STATIC SILICON_CLOCKCTRL_PROTOCOL  *mClockCtrl = NULL;
STATIC SILICON_PINCTRL_PROTOCOL    *mPinCtrl   = NULL;

//
// ---------------------------------------------------------------------------
// Low-level register helpers
// ---------------------------------------------------------------------------
//

STATIC
UINT32
EspiReadReg (
  IN ESPI_PRIVATE_DATA  *Espi,
  IN UINTN              Offset
  )
{
  return MmioRead32 ((UINTN)(Espi->RegBase + Offset));
}

STATIC
VOID
EspiWriteReg (
  IN ESPI_PRIVATE_DATA  *Espi,
  IN UINTN              Offset,
  IN UINT32             Value
  )
{
  MmioWrite32 ((UINTN)(Espi->RegBase + Offset), Value);
}

//
// The command header occupies bytes [0..6] within consecutive 32-bit words
// starting at DN_TXHDR.  EspiTxHdrReg maps byte index N to the containing
// register (DN_TXHDR + ((N+1) & ~3)), and EspiTxHdrShift gives the byte
// lane within that register.
//
STATIC
UINTN
EspiTxHdrReg (
  IN UINTN  Index
  )
{
  return ESPI_DN_TXHDR + ((Index + 1) & ~0x3U);
}

STATIC
UINTN
EspiTxHdrShift (
  IN UINTN  Index
  )
{
  return ((Index + 1) & 0x3U) * 8;
}

STATIC
VOID
EspiWriteHdr (
  IN ESPI_PRIVATE_DATA  *Espi,
  IN UINTN              Index,
  IN UINT8              Value
  )
{
  UINTN   Reg   = EspiTxHdrReg (Index);
  UINTN   Shift = EspiTxHdrShift (Index);
  UINT32  Data;

  Data  = EspiReadReg (Espi, Reg);
  Data &= ~(0xFFU << Shift);
  Data |= (UINT32)Value << Shift;
  EspiWriteReg (Espi, Reg, Data);
}

STATIC
UINT8
EspiReadHdr (
  IN ESPI_PRIVATE_DATA  *Espi,
  IN UINTN              Index
  )
{
  UINTN  Reg   = EspiTxHdrReg (Index);
  UINTN  Shift = EspiTxHdrShift (Index);

  return (UINT8)((EspiReadReg (Espi, Reg) >> Shift) & 0xFF);
}

STATIC
VOID
EspiTriggerCmd (
  IN ESPI_PRIVATE_DATA  *Espi,
  IN UINT32             CmdType
  )
{
  UINT32  Val;

  Val  = EspiReadReg (Espi, ESPI_DN_TXHDR);
  Val &= ~(ESPI_DNCMD_TYPE_MASK | ESPI_DNCMD_EN | ESPI_DNCMD_SLAVE_SEL_MASK);
  Val |= (CmdType << 0) & ESPI_DNCMD_TYPE_MASK;
  Val |= ESPI_DNCMD_EN;
  EspiWriteReg (Espi, ESPI_DN_TXHDR, Val);
}

STATIC
EFI_STATUS
EspiWaitTxIdle (
  IN ESPI_PRIVATE_DATA  *Espi
  )
{
  UINTN  Timeout = ESPI_TX_IDLE_TIMEOUT_US;

  do {
    if ((EspiReadReg (Espi, ESPI_DN_TXHDR) & ESPI_DNCMD_EN) == 0) {
      return EFI_SUCCESS;
    }

    MicroSecondDelay (1);
  } while (--Timeout != 0);

  return EFI_TIMEOUT;
}

STATIC
EFI_STATUS
EspiPollStatus (
  IN ESPI_PRIVATE_DATA  *Espi,
  IN UINT32             Expected
  )
{
  UINTN   Timeout = ESPI_CFG_TIMEOUT_US / 10;
  UINT32  Status;

  do {
    Status = EspiReadReg (Espi, ESPI_SLAVE0_INT_STS);
    if (Status == 0) {
      MicroSecondDelay (10);
      continue;
    }

    EspiWriteReg (Espi, ESPI_SLAVE0_INT_STS, Status);

    // A completion accompanied by an error is not a successful command.
    if ((Status & (ESPI_PROTOCOL_INT | ESPI_RESPONSE_INT)) != 0) {
      DEBUG ((
        DEBUG_ERROR,
        "%a: error interrupt status=0x%08x expected=0x%08x\n",
        __func__,
        Status,
        Expected
        ));
      return EFI_DEVICE_ERROR;
    }

    if ((Status & Expected) != 0) {
      return EFI_SUCCESS;
    }

    MicroSecondDelay (10);
  } while (--Timeout != 0);

  return EFI_TIMEOUT;
}

//
// ---------------------------------------------------------------------------
// Link configuration helpers (ported from Linux)
// ---------------------------------------------------------------------------
//

STATIC
UINT32
EspiFreqToSel (
  IN UINT32  Mhz
  )
{
  switch (Mhz) {
    case 66:
      return ESPI_GEN_OP_FREQ_66MHZ;
    case 50:
      return ESPI_GEN_OP_FREQ_50MHZ;
    case 33:
      return ESPI_GEN_OP_FREQ_33MHZ;
    case 25:
      return ESPI_GEN_OP_FREQ_25MHZ;
    case 20:
    default:
      return ESPI_GEN_OP_FREQ_20MHZ;
  }
}

STATIC
EFI_STATUS
EspiCmdGetConfig (
  IN  ESPI_PRIVATE_DATA  *Espi,
  IN  UINT16             Addr,
  OUT UINT32             *Value
  )
{
  EFI_STATUS  Status;

  Status = EspiWaitTxIdle (Espi);
  if (EFI_ERROR (Status)) {
    return Status;
  }

  EspiWriteHdr (Espi, 0, 0);
  EspiWriteHdr (Espi, 1, (UINT8)(Addr >> 8));
  EspiWriteHdr (Espi, 2, (UINT8)Addr);
  EspiWriteReg (
    Espi,
    ESPI_SLAVE0_INT_STS,
    ESPI_DNCMD_INT | ESPI_PROTOCOL_INT | ESPI_RESPONSE_INT
    );
  EspiTriggerCmd (Espi, ESPI_DNCMD_GET_CONFIGURATION);

  Status = EspiPollStatus (Espi, ESPI_DNCMD_INT);
  if (EFI_ERROR (Status)) {
    return Status;
  }

  *Value  = EspiReadHdr (Espi, 3);
  *Value |= (UINT32)EspiReadHdr (Espi, 4) << 8;
  *Value |= (UINT32)EspiReadHdr (Espi, 5) << 16;
  *Value |= (UINT32)EspiReadHdr (Espi, 6) << 24;

  return EFI_SUCCESS;
}

STATIC
EFI_STATUS
EspiCmdSetConfig (
  IN ESPI_PRIVATE_DATA  *Espi,
  IN UINT16             Addr,
  IN UINT32             Value
  )
{
  EFI_STATUS  Status;

  Status = EspiWaitTxIdle (Espi);
  if (EFI_ERROR (Status)) {
    return Status;
  }

  EspiWriteHdr (Espi, 0, 0);
  EspiWriteHdr (Espi, 1, (UINT8)(Addr >> 8));
  EspiWriteHdr (Espi, 2, (UINT8)Addr);
  EspiWriteHdr (Espi, 3, (UINT8)Value);
  EspiWriteHdr (Espi, 4, (UINT8)(Value >> 8));
  EspiWriteHdr (Espi, 5, (UINT8)(Value >> 16));
  EspiWriteHdr (Espi, 6, (UINT8)(Value >> 24));
  EspiWriteReg (
    Espi,
    ESPI_SLAVE0_INT_STS,
    ESPI_DNCMD_INT | ESPI_PROTOCOL_INT | ESPI_RESPONSE_INT
    );
  EspiTriggerCmd (Espi, ESPI_DNCMD_SET_CONFIGURATION);

  return EspiPollStatus (Espi, ESPI_DNCMD_INT);
}

STATIC
VOID
EspiResetController (
  IN ESPI_PRIVATE_DATA  *Espi
  )
{
  UINT32  Val;

  Val  = EspiReadReg (Espi, ESPI_GLOBAL_CONTROL_1);
  Val &= ~ESPI_ESPI_RSTN;
  EspiWriteReg (Espi, ESPI_GLOBAL_CONTROL_1, Val);

  Val  = EspiReadReg (Espi, ESPI_GLOBAL_CONTROL_1);
  Val |= ESPI_ESPI_RSTN | ESPI_SW_RST;
  EspiWriteReg (Espi, ESPI_GLOBAL_CONTROL_1, Val);
}

STATIC
VOID
EspiSendInbandReset (
  IN ESPI_PRIVATE_DATA  *Espi
  )
{
  EFI_STATUS  Status;

  EspiTriggerCmd (Espi, ESPI_DNCMD_IN_BAND_RESET);
  Status = EspiWaitTxIdle (Espi);
  if (EFI_ERROR (Status)) {
    DEBUG ((DEBUG_WARN, "%a: in-band reset TX idle timeout\n", __func__));
  }

  MicroSecondDelay (1000);
}

STATIC
UINT32
EspiBuildNegotiatedConfig (
  IN ESPI_PRIVATE_DATA  *Espi,
  IN UINT32             SlaveCaps
  )
{
  UINT32  Cfg = 0;
  UINT32  IoMode;
  UINT32  Freq;
  UINT32  SlaveIoSup;
  UINT32  SlaveFreqSup;

  if (Espi->CrcEnable && ((SlaveCaps & ESPI_GEN_CRC_ENABLE) != 0)) {
    Cfg |= ESPI_GEN_CRC_ENABLE;
  }

  if (Espi->AlertPinMode) {
    Cfg |= ESPI_GEN_ALERT_MODE_PIN;
    if (Espi->AlertOpenDrain && ((SlaveCaps & ESPI_GEN_OPEN_DRAIN_ALERT_SUP) != 0)) {
      Cfg |= ESPI_GEN_OPEN_DRAIN_ALERT_SEL;
    }
  }

  SlaveIoSup   = (SlaveCaps & ESPI_GEN_IO_MODE_SUP_MASK) >> 24;
  SlaveFreqSup = (SlaveCaps & ESPI_GEN_OP_FREQ_SUP_MASK) >> 16;

  IoMode = MIN (Espi->IoMode, SlaveIoSup);
  Freq   = MIN (EspiFreqToSel (Espi->OpFreqMhz), SlaveFreqSup);

  Cfg |= (IoMode << 26) & ESPI_GEN_IO_MODE_SEL_MASK;
  Cfg |= (Freq << 20) & ESPI_GEN_OP_FREQ_SEL_MASK;

  if (Espi->EnablePeri && ((SlaveCaps & ESPI_GEN_PERI_CHAN_SUP) != 0)) {
    Cfg |= ESPI_GEN_PERI_CHAN_SUP;
  }

  if (Espi->EnableVwire && ((SlaveCaps & ESPI_GEN_VWIRE_CHAN_SUP) != 0)) {
    Cfg |= ESPI_GEN_VWIRE_CHAN_SUP;
  }

  if (Espi->EnableOob && ((SlaveCaps & ESPI_GEN_OOB_CHAN_SUP) != 0)) {
    Cfg |= ESPI_GEN_OOB_CHAN_SUP;
  }

  if (Espi->EnableFlash && ((SlaveCaps & ESPI_GEN_FLASH_CHAN_SUP) != 0)) {
    Cfg |= ESPI_GEN_FLASH_CHAN_SUP;
  }

  return Cfg;
}

STATIC
EFI_STATUS
EspiConfigureChannels (
  IN ESPI_PRIVATE_DATA  *Espi,
  IN UINT32             Cfg
  )
{
  EFI_STATUS  Status;

  if ((Cfg & ESPI_GEN_PERI_CHAN_SUP) != 0) {
    Status = EspiCmdSetConfig (Espi, ESPI_SLAVE_PERI_CFG, ESPI_ENABLE_PR_CHANNEL);
    if (EFI_ERROR (Status)) {
      return Status;
    }
  }

  if ((Cfg & ESPI_GEN_VWIRE_CHAN_SUP) != 0) {
    Status = EspiCmdSetConfig (Espi, ESPI_SLAVE_VWIRE_CFG, ESPI_ENABLE_VW_CHANNEL);
    if (EFI_ERROR (Status)) {
      return Status;
    }
  }

  if ((Cfg & ESPI_GEN_OOB_CHAN_SUP) != 0) {
    Status = EspiCmdSetConfig (Espi, ESPI_SLAVE_OOB_CFG, ESPI_ENABLE_OOB_CHANNEL);
    if (EFI_ERROR (Status)) {
      return Status;
    }
  }

  if ((Cfg & ESPI_GEN_FLASH_CHAN_SUP) != 0) {
    Status = EspiCmdSetConfig (Espi, ESPI_SLAVE_FLASH_CFG, ESPI_ENABLE_FLASH_CHANNEL);
    if (EFI_ERROR (Status)) {
      return Status;
    }
  }

  return EFI_SUCCESS;
}

STATIC
EFI_STATUS
EspiNegotiateOnce (
  IN  ESPI_PRIVATE_DATA  *Espi,
  OUT UINT32             *SlaveCaps,
  OUT UINT32             *Cfg
  )
{
  EFI_STATUS  Status;

  Status = EspiCmdGetConfig (Espi, ESPI_SLAVE_GEN_CFG, SlaveCaps);
  if (EFI_ERROR (Status)) {
    return Status;
  }

  // A rebooting slave can complete a controller command with an empty data
  // word. Never publish a ready EC link without its required peripheral channel.
  // Keep retrying negotiation until the slave reports real capabilities.
  if ((*SlaveCaps == 0) || (*SlaveCaps == MAX_UINT32) ||
      (Espi->EnablePeri && ((*SlaveCaps & ESPI_GEN_PERI_CHAN_SUP) == 0))) {
    return EFI_NOT_READY;
  }

  *Cfg   = EspiBuildNegotiatedConfig (Espi, *SlaveCaps);
  Status = EspiConfigureChannels (Espi, *Cfg);
  if (EFI_ERROR (Status)) {
    return Status;
  }

  return EspiCmdSetConfig (Espi, ESPI_SLAVE_GEN_CFG, *Cfg);
}

STATIC
BOOLEAN
EspiNegotiationTimedOut (
  IN UINT64  Start
  )
{
  UINT64  Elapsed;

  Elapsed = GetTimeInNanoSecond (GetPerformanceCounter () - Start);
  return Elapsed >= (ESPI_NEGOTIATION_TIMEOUT_US * 1000ULL);
}

STATIC
VOID
EspiApplyControllerConfig (
  IN ESPI_PRIVATE_DATA  *Espi,
  IN UINT32             Cfg
  )
{
  UINT32  Val;
  UINT32  Mask;

  Mask = ESPI_CRC_CHECK_EN | ESPI_ALERT_MODE_SEL | ESPI_IO_MODE_SEL_MASK |
         ESPI_CLK_FREQ_SEL_MASK | ESPI_PR_CHANNEL_ENABLE |
         ESPI_VW_CHANNEL_ENABLE | ESPI_OOB_CHANNEL_ENABLE |
         ESPI_FLASH_CHANNEL_ENABLE;

  Val  = EspiReadReg (Espi, ESPI_SLAVE0_CONFIG);
  Val &= ~Mask;

  if ((Cfg & ESPI_GEN_CRC_ENABLE) != 0) {
    Val |= ESPI_CRC_CHECK_EN;
  }

  if ((Cfg & ESPI_GEN_ALERT_MODE_PIN) != 0) {
    Val |= ESPI_ALERT_MODE_SEL;
  }

  Val |= (((Cfg & ESPI_GEN_IO_MODE_SEL_MASK) >> 26) << 28) & ESPI_IO_MODE_SEL_MASK;
  Val |= (((Cfg & ESPI_GEN_OP_FREQ_SEL_MASK) >> 20) << 25) & ESPI_CLK_FREQ_SEL_MASK;

  if ((Cfg & ESPI_GEN_PERI_CHAN_SUP) != 0) {
    Val |= ESPI_PR_CHANNEL_ENABLE;
  }

  if ((Cfg & ESPI_GEN_VWIRE_CHAN_SUP) != 0) {
    Val |= ESPI_VW_CHANNEL_ENABLE;
  }

  if ((Cfg & ESPI_GEN_OOB_CHAN_SUP) != 0) {
    Val |= ESPI_OOB_CHANNEL_ENABLE;
  }

  if ((Cfg & ESPI_GEN_FLASH_CHAN_SUP) != 0) {
    Val |= ESPI_FLASH_CHANNEL_ENABLE;
  }

  EspiWriteReg (Espi, ESPI_SLAVE0_CONFIG, Val);
}

STATIC
VOID
EspiProgramWindow (
  IN ESPI_PRIVATE_DATA  *Espi
  )
{
  UINT32  Val;

  Val  = EspiReadReg (Espi, ESPI_GLOBAL_CONTROL_0);
  Val &= ~(ESPI_CONTROL_WATCHDOG_CNT_MASK | ESPI_MST_STOP_EN);
  Val |= ESPI_CONTROL_WATCHDOG_EN;
  Val |= (Espi->WatchdogTimeout << 8) & ESPI_CONTROL_WATCHDOG_CNT_MASK;
  if (Espi->AutoGating) {
    Val |= ESPI_MST_STOP_EN;
  }

  EspiWriteReg (Espi, ESPI_GLOBAL_CONTROL_0, Val);

  EspiWriteReg (Espi, ESPI_PR_BASE_ADDR_MEM0, (UINT32)Espi->ShmPhys);
  EspiWriteReg (Espi, ESPI_PR_BASE_ADDR_MEM1, (UINT32)Espi->IoPhys);
}

STATIC
BOOLEAN
EspiWindowFits32 (
  IN EFI_PHYSICAL_ADDRESS  Base,
  IN UINT64                Size
  )
{
  if ((Size == 0) || (Base > MAX_UINT32)) {
    return FALSE;
  }

  return (Size - 1) <= (MAX_UINT32 - Base);
}

//
// ---------------------------------------------------------------------------
// PHY bring-up via the Clock and PinCtrl frameworks
// ---------------------------------------------------------------------------
//

STATIC
EFI_STATUS
EspiPhySetup (
  IN ESPI_PRIVATE_DATA  *Espi
  )
{
  EFI_STATUS  Status;

  //
  // Mux the eSPI pads (and apply their pull / voltage configuration) through
  // the PinCtrl framework.
  //
  Status = mPinCtrl->SetPinGroupByName (mPinCtrl, ESPI_PINCTRL_GROUP_NAME);
  if (EFI_ERROR (Status)) {
    DEBUG ((
      DEBUG_ERROR,
      "%a: pinctrl group \"%a\" failed: %r\n",
      __func__,
      ESPI_PINCTRL_GROUP_NAME,
      Status
      ));
    return Status;
  }

  //
  // Enable the eSPI master/serial clocks (and release their resets) through
  // the Clock framework.
  //
  Status = mClockCtrl->SetClockState (mClockCtrl, ESPI_CLOCK_NAME, ENABLE_CLOCK);
  if (EFI_ERROR (Status)) {
    DEBUG ((
      DEBUG_ERROR,
      "%a: clock \"%a\" enable failed: %r\n",
      __func__,
      ESPI_CLOCK_NAME,
      Status
      ));
    return Status;
  }

  MicroSecondDelay (20);
  return EFI_SUCCESS;
}

STATIC
EFI_STATUS
EspiBringUp (
  IN ESPI_PRIVATE_DATA  *Espi
  )
{
  EFI_STATUS  LastStatus;
  EFI_STATUS  Status;
  UINT64      Start;
  UINTN       Attempt;
  UINT32      SlaveCaps;
  UINT32      Cfg;

  Espi->SlaveReady = FALSE;

  Status = EspiPhySetup (Espi);
  if (EFI_ERROR (Status)) {
    return Status;
  }

  //
  // Clear all interrupt status, reset the controller, and send an in-band
  // reset to the slave.
  //
  EspiWriteReg (Espi, ESPI_SLAVE0_INT_STS, ESPI_ALL_INT);
  EspiResetController (Espi);
  EspiSendInbandReset (Espi);

  //
  // The slave needs time to finish its reset path before it accepts
  // configuration commands.  Retry negotiation without resetting either
  // endpoint again; repeated resets restart the slave's settle interval.
  //
  Start      = GetPerformanceCounter ();
  LastStatus = EFI_TIMEOUT;
  Attempt    = 0;
  MicroSecondDelay (ESPI_SLAVE_SETTLE_US);

  while (!EspiNegotiationTimedOut (Start)) {
    Attempt++;
    Status = EspiNegotiateOnce (Espi, &SlaveCaps, &Cfg);
    if (!EFI_ERROR (Status)) {
      Espi->SlaveCaps  = SlaveCaps;
      Espi->SlaveReady = TRUE;
      EspiApplyControllerConfig (Espi, Cfg);
      EspiProgramWindow (Espi);

      DEBUG ((
        DEBUG_INFO,
        "%a: ready after %u attempt(s), slave_caps=0x%08x cfg=0x%08x "
        "SLAVE0_CONFIG=0x%08x MASTER_CAP=0x%08x\n",
        __func__,
        Attempt,
        SlaveCaps,
        Cfg,
        EspiReadReg (Espi, ESPI_SLAVE0_CONFIG),
        EspiReadReg (Espi, ESPI_MASTER_CAP)
        ));

      return EFI_SUCCESS;
    }

    LastStatus = EFI_ERROR (Status) ? Status : EFI_TIMEOUT;
    DEBUG ((
      DEBUG_WARN,
      "%a: negotiation attempt %u failed: %r\n",
      __func__,
      Attempt,
      LastStatus
      ));

    if (EspiNegotiationTimedOut (Start)) {
      break;
    }

    MicroSecondDelay (ESPI_NEGOTIATION_RETRY_US);
  }

  DEBUG ((
    DEBUG_ERROR,
    "%a: negotiation timed out after %u attempt(s), last status: %r\n",
    __func__,
    Attempt,
    LastStatus
    ));

  return LastStatus;
}

//
// ---------------------------------------------------------------------------
// Protocol implementation
// ---------------------------------------------------------------------------
//

STATIC
EFI_STATUS
EFIAPI
EspiProtoIoRead8 (
  IN  SPACEMIT_ESPI_PROTOCOL  *This,
  IN  UINT16                  Port,
  OUT UINT8                   *Value
  )
{
  ESPI_PRIVATE_DATA  *Espi;
  UINT32             InterruptStatus;
  UINT32             ResponseStatus;

  if ((This == NULL) || (Value == NULL)) {
    return EFI_INVALID_PARAMETER;
  }

  Espi = ESPI_PRIVATE_FROM_PROTOCOL (This);
  if (!Espi->SlaveReady) {
    return EFI_NOT_READY;
  }

  if (Port >= Espi->IoSize) {
    return EFI_INVALID_PARAMETER;
  }

  //
  // Clear any latched response-error bits (NO_RSP, NON_FATAL, FATAL) left
  // over from a previous failed cycle.  Without this, the controller may
  // refuse to issue a new non-posted I/O read cycle after a prior timeout.
  // Linux handles the equivalent via its interrupt handler; we do it here
  // since UEFI has no interrupt-driven path for PC-channel I/O.
  //
  EspiWriteReg (Espi, ESPI_SLAVE0_INT_STS, ESPI_RESPONSE_INT);

  *Value = MmioRead8 (Espi->IoBase + Port);

  InterruptStatus = EspiReadReg (Espi, ESPI_SLAVE0_INT_STS);
  ResponseStatus  = InterruptStatus & ESPI_RESPONSE_INT;
  if (ResponseStatus != 0) {
    EspiWriteReg (Espi, ESPI_SLAVE0_INT_STS, ResponseStatus);
    DEBUG ((
      DEBUG_ERROR,
      "EspiDxe: IoRead8(port=0x%02x) response error INT_STS=0x%08x\n",
      Port,
      InterruptStatus
      ));
    *Value = MAX_UINT8;
    return EFI_DEVICE_ERROR;
  }

  //
  // Diagnostic: capture INT_STS immediately after the read so we can distinguish
  //   NO_RSP=1 (watchdog fired, EC never returned a completion)  from
  //   NO_RSP=0 (EC returned data; if *Value==0xFF it is the actual register value).
  //
  if (*Value == 0xFF) {
    DEBUG ((
      DEBUG_WARN,
      "EspiDxe: IoRead8(port=0x%02x)=0xFF  INT_STS=0x%08x\n",
      Port,
      InterruptStatus
      ));
  }

  return EFI_SUCCESS;
}

STATIC
EFI_STATUS
EFIAPI
EspiProtoIoWrite8 (
  IN SPACEMIT_ESPI_PROTOCOL  *This,
  IN UINT16                  Port,
  IN UINT8                   Value
  )
{
  ESPI_PRIVATE_DATA  *Espi;

  if (This == NULL) {
    return EFI_INVALID_PARAMETER;
  }

  Espi = ESPI_PRIVATE_FROM_PROTOCOL (This);
  if (!Espi->SlaveReady) {
    return EFI_NOT_READY;
  }

  if (Port >= Espi->IoSize) {
    return EFI_INVALID_PARAMETER;
  }

  MmioWrite8 (Espi->IoBase + Port, Value);
  return EFI_SUCCESS;
}

STATIC
BOOLEAN
EFIAPI
EspiProtoLinkReady (
  IN SPACEMIT_ESPI_PROTOCOL  *This
  )
{
  if (This == NULL) {
    return FALSE;
  }

  return ESPI_PRIVATE_FROM_PROTOCOL (This)->SlaveReady;
}

STATIC
EFI_STATUS
EFIAPI
EspiProtoRecover (
  IN SPACEMIT_ESPI_PROTOCOL  *This
  )
{
  ESPI_PRIVATE_DATA  *Espi;
  EFI_STATUS         Status;

  if (This == NULL) {
    return EFI_INVALID_PARAMETER;
  }

  Espi   = ESPI_PRIVATE_FROM_PROTOCOL (This);
  Status = EspiBringUp (Espi);
  if (EFI_ERROR (Status)) {
    return Status;
  }

  return Espi->SlaveReady ? EFI_SUCCESS : EFI_NOT_READY;
}

STATIC
EFI_STATUS
EFIAPI
EspiProtoGetSlaveCaps (
  IN  SPACEMIT_ESPI_PROTOCOL  *This,
  OUT UINT32                  *Capabilities
  )
{
  ESPI_PRIVATE_DATA  *Espi;

  if ((This == NULL) || (Capabilities == NULL)) {
    return EFI_INVALID_PARAMETER;
  }

  Espi = ESPI_PRIVATE_FROM_PROTOCOL (This);
  if (!Espi->SlaveReady) {
    return EFI_NOT_READY;
  }

  *Capabilities = Espi->SlaveCaps;
  return EFI_SUCCESS;
}

STATIC
EFI_STATUS
EFIAPI
EspiPrepareNativeHandoff (
  IN SPACEMIT_ESPI_PROTOCOL  *This
  )
{
  ESPI_PRIVATE_DATA  *Espi;

  if (This == NULL) {
    return EFI_INVALID_PARAMETER;
  }

  Espi = ESPI_PRIVATE_FROM_PROTOCOL (This);
  if (!Espi->SlaveReady) {
    return EFI_NOT_READY;
  }

  // Preserve peripheral/shared-memory decode; clear stale POST-time latches.
  EspiWriteReg (Espi, ESPI_SLAVE0_RXVW_STS, MAX_UINT32);
  EspiWriteReg (Espi, ESPI_SLAVE0_INT_STS, ESPI_ALL_INT);
  EspiWriteReg (Espi, ESPI_SLAVE0_INT_EN, ESPI_VW_RX_INT);
  return EFI_SUCCESS;
}

//
// ---------------------------------------------------------------------------
// Driver entry point
// ---------------------------------------------------------------------------
//

EFI_STATUS
EFIAPI
EspiDxeEntryPoint (
  IN EFI_HANDLE        ImageHandle,
  IN EFI_SYSTEM_TABLE  *SystemTable
  )
{
  EFI_STATUS         Status;
  ESPI_PRIVATE_DATA  *Espi;
  EFI_HANDLE         Handle;

  if (!PcdGetBool (PcdEspiModeEnable)) {
    DEBUG ((DEBUG_INFO, "%a: eSPI mode disabled by PCD\n", __func__));
    return EFI_SUCCESS;
  }

  Status = gBS->LocateProtocol (
                  &gSpacemitSiliconClockCtrlProtocolGuid,
                  NULL,
                  (VOID **)&mClockCtrl
                  );
  if (EFI_ERROR (Status)) {
    return Status;
  }

  Status = gBS->LocateProtocol (
                  &gSpacemitSiliconPinCtrlProtocolGuid,
                  NULL,
                  (VOID **)&mPinCtrl
                  );
  if (EFI_ERROR (Status)) {
    return Status;
  }

  Espi = AllocateZeroPool (sizeof (ESPI_PRIVATE_DATA));
  if (Espi == NULL) {
    return EFI_OUT_OF_RESOURCES;
  }

  Espi->RegBase         = PcdGet64 (PcdEspiRegBase);
  Espi->IoBase          = PcdGet64 (PcdEspiIoBaseAddress);
  Espi->IoSize          = PcdGet64 (PcdEspiIoSize);
  Espi->IoPhys          = PcdGet64 (PcdEspiIoBaseAddress);
  Espi->ShmPhys         = PcdGet64 (PcdEspiShmBaseAddress);
  Espi->ShmSize         = PcdGet64 (PcdEspiShmSize);
  Espi->OpFreqMhz       = PcdGet32 (PcdEspiOpFreqMhz);
  Espi->WatchdogTimeout = PcdGet32 (PcdEspiWatchdogTimeout);
  Espi->IoMode          = ESPI_GEN_IO_MODE_SINGLE;
  switch (Espi->OpFreqMhz) {
    case 20:
    case 25:
    case 33:
    case 50:
    case 66:
      break;
    default:
      DEBUG ((
        DEBUG_ERROR,
        "%a: unsupported eSPI frequency %u MHz\n",
        __func__,
        Espi->OpFreqMhz
        ));
      Status = EFI_INVALID_PARAMETER;
      goto Cleanup;
  }

  if (Espi->WatchdogTimeout > MAX_UINT16) {
    DEBUG ((
      DEBUG_ERROR,
      "%a: watchdog timeout exceeds 16-bit field\n",
      __func__
      ));
    Status = EFI_INVALID_PARAMETER;
    goto Cleanup;
  }

  Espi->CrcEnable      = TRUE;
  Espi->AlertPinMode   = FALSE;
  Espi->AlertOpenDrain = TRUE;
  Espi->EnablePeri     = (PcdGet8 (PcdEspiChannelMask) & BIT0) != 0;
  Espi->EnableVwire    = (PcdGet8 (PcdEspiChannelMask) & BIT1) != 0;
  Espi->EnableOob      = (PcdGet8 (PcdEspiChannelMask) & BIT2) != 0;
  Espi->EnableFlash    = (PcdGet8 (PcdEspiChannelMask) & BIT3) != 0;
  Espi->AutoGating     = FALSE;    // MST_STOP_EN gates clock after first I/O, breaking subsequent cycles

  if ((Espi->RegBase > MAX_UINTN) || (Espi->IoBase > MAX_UINTN) ||
      (Espi->ShmPhys > MAX_UINTN))
  {
    DEBUG ((DEBUG_ERROR, "%a: MMIO address exceeds native address width\n", __func__));
    Status = EFI_UNSUPPORTED;
    goto Cleanup;
  }

  if (!EspiWindowFits32 (Espi->ShmPhys, Espi->ShmSize) ||
      !EspiWindowFits32 (Espi->IoPhys, Espi->IoSize))
  {
    DEBUG ((DEBUG_ERROR, "%a: eSPI window exceeds 32-bit controller range\n", __func__));
    Status = EFI_UNSUPPORTED;
    goto Cleanup;
  }

  Espi->Protocol.Revision     = SPACEMIT_ESPI_PROTOCOL_REVISION;
  Espi->Protocol.IoRead8      = EspiProtoIoRead8;
  Espi->Protocol.IoWrite8     = EspiProtoIoWrite8;
  Espi->Protocol.LinkReady    = EspiProtoLinkReady;
  Espi->Protocol.Recover      = EspiProtoRecover;
  Espi->Protocol.GetSlaveCaps = EspiProtoGetSlaveCaps;
  Espi->Protocol.PrepareNativeHandoff = EspiPrepareNativeHandoff;

  //
  // Make the controller registers and eSPI windows MMIO-accessible.
  // MapRegToGcdMmioSpace() may reuse pre-existing descriptors and does not
  // report descriptor ownership.  Consequently the failure path must not
  // remove mappings: doing so could remove a region installed by another
  // DXE driver.  These fixed platform mappings remain valid if startup fails.
  //
  Status = MapRegToGcdMmioSpace (Espi->RegBase, SIZE_4KB);
  if (EFI_ERROR (Status)) {
    DEBUG ((DEBUG_ERROR, "%a: failed to map RegBase: %r\n", __func__, Status));
    goto Cleanup;
  }

  Status = MapRegToGcdMmioSpace (Espi->IoBase, Espi->IoSize);
  if (EFI_ERROR (Status)) {
    DEBUG ((DEBUG_ERROR, "%a: failed to map IoBase: %r\n", __func__, Status));
    goto Cleanup;
  }

  Status = MapRegToGcdMmioSpace (Espi->ShmPhys, Espi->ShmSize);
  if (EFI_ERROR (Status)) {
    DEBUG ((DEBUG_ERROR, "%a: failed to map ShmPhys: %r\n", __func__, Status));
    goto Cleanup;
  }

  Status = EspiBringUp (Espi);
  if (EFI_ERROR (Status)) {
    DEBUG ((DEBUG_ERROR, "%a: bring-up failed: %r\n", __func__, Status));
    goto Cleanup;
  }

  Handle = NULL;
  Status = gBS->InstallMultipleProtocolInterfaces (
                  &Handle,
                  &gSpacemitEspiProtocolGuid,
                  &Espi->Protocol,
                  NULL
                  );
  if (EFI_ERROR (Status)) {
    goto Cleanup;
  }

  DEBUG ((
    DEBUG_INFO,
    "%a: eSPI protocol installed (link ready)\n",
    __func__
    ));

  return EFI_SUCCESS;

Cleanup:
  FreePool (Espi);
  return Status;
}
