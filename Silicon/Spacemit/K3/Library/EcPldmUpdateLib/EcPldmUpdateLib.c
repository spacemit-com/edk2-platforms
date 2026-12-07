/** @file
  EC MMBI 1.1 / MCTP / PLDM firmware-update backend.
  Caller owns an EcHost session for every transport operation.

  Copyright (c) 2026, SpacemiT Co., Ltd. All rights reserved.

  SPDX-License-Identifier: BSD-2-Clause-Patent
**/
#include <Uefi.h>
#include <Library/BaseCryptLib.h>
#include <Library/BaseLib.h>
#include <Library/BaseMemoryLib.h>
#include <Library/DebugLib.h>
#include <Library/EcPldmUpdateLib.h>
#include <Library/IoLib.h>
#include <Library/MemoryAllocationLib.h>
#include <Library/TimerLib.h>

#define EC_FMP_MAX_IMAGE_SIZE    EC_HOST_MAX_IMAGE_SIZE
#define EC_MMBI_SIZE             0x400U
#define EC_MMBI_DESCRIPTOR_SIZE  0x40U
#define EC_MMBI_VERSION_1_1      0x02U
#define EC_MMBI_PACKET_MCTP      0x04U
#define EC_MMBI_UP               BIT1
#define EC_MMBI_RESET            BIT0
#define EC_MMBI_READY            BIT0
#define EC_MMBI_POINTER_MASK     0xFFFFFFFCU
#define EC_MMBI_MAX_PACKET       340U
//
// Four-byte packet header, maximum payload, and one reserved empty slot.
//
#define EC_MMBI_MIN_RING_SIZE       348U
#define EC_MMBI_DESC_B2H_BASE       0x08U
#define EC_MMBI_DESC_H2B_BASE       0x0CU
#define EC_MMBI_DESC_B2H_LENGTH     0x10U
#define EC_MMBI_DESC_H2B_LENGTH     0x14U
#define EC_MMBI_DESC_BUFFER_TYPE    0x18U
#define EC_MMBI_DESC_VPSCB          0x20U
#define EC_MMBI_DESC_PROTOCOL_TYPE  0x35U
#define EC_MMBI_BUFFER_TYPE_VPSCB   0x01U
#define EC_MMBI_PROTOCOL_MULTI      0x01U

#define EC_MCTP_PLDM             0x01U
#define EC_MCTP_SOM              BIT7
#define EC_MCTP_EOM              BIT6
#define EC_MCTP_PACKET_SEQUENCE  (BIT5 | BIT4)
#define EC_MCTP_TAG_OWNER        BIT3

#define EC_PLDM_REQUEST                  BIT7
#define EC_PLDM_INSTANCE_MASK            0x1FU
#define EC_PLDM_FW_UPDATE                0x05U
#define EC_PLDM_SUCCESS                  0x00U
#define EC_PLDM_GET_FW_PARAMETERS        0x02U
#define EC_PLDM_REQUEST_UPDATE           0x10U
#define EC_PLDM_GET_PACKAGE_DATA         0x11U
#define EC_PLDM_PASS_COMPONENT_TABLE     0x13U
#define EC_PLDM_UPDATE_COMPONENT         0x14U
#define EC_PLDM_REQUEST_FW_DATA          0x15U
#define EC_PLDM_TRANSFER_COMPLETE        0x16U
#define EC_PLDM_VERIFY_COMPLETE          0x17U
#define EC_PLDM_APPLY_COMPLETE           0x18U
#define EC_PLDM_ACTIVATE_FW              0x1AU
#define EC_PLDM_CANCEL_UPDATE            0x1DU
#define EC_PLDM_TRANSFER_START_END       0x05U
#define EC_PLDM_TRANSFER_SIZE            256U
#define EC_PLDM_BASELINE_TRANSFER_SIZE   32U
#define EC_PLDM_PACKAGE_DATA_SIZE        48U
#define EC_PLDM_FORCE_UPDATE             BIT0
#define EC_PLDM_DATA_OUT_OF_RANGE        0x82U
#define EC_PLDM_INVALID_TRANSFER_LENGTH  0x83U
#define EC_PLDM_MAX_DEVICE_REQUESTS      \
  (2U * ((EC_FMP_MAX_IMAGE_SIZE + EC_PLDM_TRANSFER_SIZE - 1U) / \
         EC_PLDM_TRANSFER_SIZE) + 3U)

#define EC_PLDM_FW_PARAMS_MIN_SIZE        14U
#define EC_PLDM_FW_PARAMS_COMPONENTS      8U
#define EC_PLDM_FW_PARAMS_ACTIVE_TYPE     10U
#define EC_PLDM_FW_PARAMS_ACTIVE_LENGTH   11U
#define EC_PLDM_FW_PARAMS_PENDING_TYPE    12U
#define EC_PLDM_FW_PARAMS_PENDING_LENGTH  13U
#define EC_PLDM_FW_PARAMS_STRINGS         14U
#define EC_PLDM_COMPONENT_ENTRY_SIZE      39U
#define EC_PLDM_COMPONENT_STAMP_OFFSET    5U
#define EC_FMP_VERSION_NAME_LENGTH        16U
#define EC_PLDM_STRING_ASCII              1U

#define EC_MMBI_ATTACH_TIMEOUT_US    3000000U
#define EC_MMBI_SEND_TIMEOUT_US      1000000U
#define EC_PLDM_RESPONSE_TIMEOUT_US  10000000U
#define EC_PLDM_FD_TIMEOUT_US        30000000U

typedef struct {
  SPACEMIT_EC_HOST_PROTOCOL    *Host;
  EC_HOST_SESSION              *Session;
  UINTN                        Base;
  UINT32                       B2hOffset;
  UINT32                       B2hLength;
  UINT32                       H2bOffset;
  UINT32                       H2bLength;
  UINT32                       RosOffset;
  UINT32                       RwsOffset;
} EC_MMBI;

typedef enum {
  EcPldmStageTransfer,
  EcPldmStageVerify,
  EcPldmStageApply
} EC_PLDM_UPDATE_STAGE;

typedef struct {
  EC_MMBI    Mmbi;
  UINT8      Instance;
  UINT8      Tag;
} EC_PLDM_CONTEXT;

STATIC
UINT16
ReadLe16 (
  IN CONST UINT8  *Data
  )
{
  return (UINT16)(Data[0] | ((UINT16)Data[1] << 8));
}

STATIC
UINT32
ReadLe32 (
  IN CONST UINT8  *Data
  )
{
  return (UINT32)Data[0] | ((UINT32)Data[1] << 8) |
         ((UINT32)Data[2] << 16) | ((UINT32)Data[3] << 24);
}

STATIC
VOID
WriteLe16 (
  OUT UINT8   *Data,
  IN  UINT16  Value
  )
{
  Data[0] = (UINT8)Value;
  Data[1] = (UINT8)(Value >> 8);
}

STATIC
VOID
WriteLe32 (
  OUT UINT8   *Data,
  IN  UINT32  Value
  )
{
  Data[0] = (UINT8)Value;
  Data[1] = (UINT8)(Value >> 8);
  Data[2] = (UINT8)(Value >> 16);
  Data[3] = (UINT8)(Value >> 24);
}

STATIC
UINT32
MmbiReadBe32 (
  IN UINTN  Address
  )
{
  UINT32  Value;

  Value = MmioRead32 (Address);
  MemoryFence ();
  return SwapBytes32 (Value);
}

STATIC
VOID
MmbiWriteBe32 (
  IN UINTN   Address,
  IN UINT32  Value
  )
{
  MemoryFence ();
  MmioWrite32 (Address, SwapBytes32 (Value));
  MemoryFence ();
}

STATIC
UINT32
RingFilled (
  IN UINT32  WritePointer,
  IN UINT32  ReadPointer,
  IN UINT32  Length
  )
{
  return (WritePointer >= ReadPointer) ?
         WritePointer - ReadPointer : Length - (ReadPointer - WritePointer);
}

STATIC
VOID
RingRead (
  IN  EC_MMBI  *Mmbi,
  IN  UINT32   Offset,
  IN  UINT32   Length,
  IN  UINT32   Position,
  OUT UINT8    *Data,
  IN  UINTN    Count
  )
{
  UINTN  Index;

  for (Index = 0; Index < Count; Index++) {
    Data[Index] = MmioRead8 (
                    Mmbi->Base + Offset + ((Position + Index) % Length)
                    );
  }
}

STATIC
VOID
RingWrite (
  IN EC_MMBI      *Mmbi,
  IN UINT32       Offset,
  IN UINT32       Length,
  IN UINT32       Position,
  IN CONST UINT8  *Data,
  IN UINTN        Count
  )
{
  UINTN  Index;

  for (Index = 0; Index < Count; Index++) {
    MmioWrite8 (
      Mmbi->Base + Offset + ((Position + Index) % Length),
      Data[Index]
      );
  }
}

STATIC
BOOLEAN
MmbiReady (
  IN EC_MMBI  *Mmbi
  )
{
  UINT32  BmcStatus;
  UINT32  HostStatus;

  BmcStatus  = MmbiReadBe32 (Mmbi->Base + Mmbi->RosOffset);
  HostStatus = MmbiReadBe32 (Mmbi->Base + Mmbi->RwsOffset);
  return (BOOLEAN)(((BmcStatus & EC_MMBI_UP) != 0) &&
                   ((BmcStatus & EC_MMBI_RESET) == 0) &&
                   ((HostStatus & EC_MMBI_UP) != 0) &&
                   ((HostStatus & EC_MMBI_RESET) == 0));
}

STATIC
BOOLEAN
MmbiDecodeOffset (
  IN  EC_MMBI  *Mmbi,
  IN  UINTN    DescriptorOffset,
  OUT UINT32   *DecodedOffset
  )
{
  UINT32  EncodedOffset;

  EncodedOffset = MmbiReadBe32 (Mmbi->Base + DescriptorOffset);
  if (EncodedOffset > EC_MMBI_SIZE / 8U) {
    return FALSE;
  }

  *DecodedOffset = EncodedOffset * 8U;
  return TRUE;
}

STATIC
BOOLEAN
MmbiRangeValid (
  IN UINT32  Offset,
  IN UINT32  Length
  )
{
  return (BOOLEAN)((Offset <= EC_MMBI_SIZE) &&
                   (Length <= EC_MMBI_SIZE - Offset));
}

STATIC
BOOLEAN
MmbiRangesOverlap (
  IN UINT32  Offset1,
  IN UINT32  Length1,
  IN UINT32  Offset2,
  IN UINT32  Length2
  )
{
  return (BOOLEAN)((Offset1 < Offset2 + Length2) &&
                   (Offset2 < Offset1 + Length1));
}

STATIC
EFI_STATUS
MmbiAttach (
  IN OUT EC_MMBI  *Mmbi
  )
{
  STATIC CONST UINT8      Signature[] = { '#', 'M', 'M', 'B', 'I', '$' };
  UINTN                   Elapsed;
  UINTN                   Index;
  UINT32                  BmcWritePointer;
  UINT32                  BmcReadPointer;
  EC_HOST_UPDATE_CHANNEL  Channel;
  EFI_STATUS              Status;

  Status = Mmbi->Host->GetUpdateChannel (Mmbi->Host, Mmbi->Session, &Channel);
  if (EFI_ERROR (Status)) {
    return Status;
  }

  if ((Channel.Size != EC_MMBI_SIZE) || (Channel.MaximumPacketSize < EC_MMBI_MAX_PACKET) ||
      (Channel.Base == 0) || ((Channel.Base & 3) != 0))
  {
    return EFI_UNSUPPORTED;
  }

  Mmbi->Base = Channel.Base;

  for (Elapsed = 0; Elapsed < EC_MMBI_ATTACH_TIMEOUT_US; Elapsed += 1000U) {
    for (Index = 0; Index < ARRAY_SIZE (Signature); Index++) {
      if (MmioRead8 (Mmbi->Base + Index) != Signature[Index]) {
        break;
      }
    }

    if ((Index == ARRAY_SIZE (Signature)) &&
        (MmioRead8 (Mmbi->Base + 6U) == EC_MMBI_VERSION_1_1))
    {
      break;
    }

    MicroSecondDelay (1000U);
  }

  if (Elapsed >= EC_MMBI_ATTACH_TIMEOUT_US) {
    return EFI_TIMEOUT;
  }

  if (!MmbiDecodeOffset (Mmbi, EC_MMBI_DESC_B2H_BASE, &Mmbi->B2hOffset) ||
      !MmbiDecodeOffset (Mmbi, EC_MMBI_DESC_H2B_BASE, &Mmbi->H2bOffset) ||
      !MmbiDecodeOffset (Mmbi, EC_MMBI_DESC_VPSCB, &Mmbi->RosOffset) ||
      !MmbiDecodeOffset (
         Mmbi,
         EC_MMBI_DESC_VPSCB + sizeof (UINT32),
         &Mmbi->RwsOffset
         ))
  {
    return EFI_PROTOCOL_ERROR;
  }

  Mmbi->B2hLength = MmbiReadBe32 (Mmbi->Base + EC_MMBI_DESC_B2H_LENGTH);
  Mmbi->H2bLength = MmbiReadBe32 (Mmbi->Base + EC_MMBI_DESC_H2B_LENGTH);
  if ((MmioRead8 (Mmbi->Base + EC_MMBI_DESC_BUFFER_TYPE) !=
       EC_MMBI_BUFFER_TYPE_VPSCB) ||
      (MmioRead8 (Mmbi->Base + EC_MMBI_DESC_PROTOCOL_TYPE) !=
       EC_MMBI_PROTOCOL_MULTI) ||
      (Mmbi->B2hOffset < EC_MMBI_DESCRIPTOR_SIZE) ||
      (Mmbi->H2bOffset < EC_MMBI_DESCRIPTOR_SIZE) ||
      (Mmbi->RosOffset < EC_MMBI_DESCRIPTOR_SIZE) ||
      (Mmbi->RwsOffset < EC_MMBI_DESCRIPTOR_SIZE) ||
      (Mmbi->B2hLength < EC_MMBI_MIN_RING_SIZE) ||
      (Mmbi->H2bLength < EC_MMBI_MIN_RING_SIZE) ||
      (((Mmbi->B2hOffset | Mmbi->H2bOffset | Mmbi->B2hLength |
         Mmbi->H2bLength) & (sizeof (UINT32) - 1U)) != 0U) ||
      !MmbiRangeValid (Mmbi->B2hOffset, Mmbi->B2hLength) ||
      !MmbiRangeValid (Mmbi->H2bOffset, Mmbi->H2bLength) ||
      !MmbiRangeValid (Mmbi->RosOffset, 2U * sizeof (UINT32)) ||
      !MmbiRangeValid (Mmbi->RwsOffset, 2U * sizeof (UINT32)) ||
      MmbiRangesOverlap (
        Mmbi->B2hOffset,
        Mmbi->B2hLength,
        Mmbi->H2bOffset,
        Mmbi->H2bLength
        ) ||
      MmbiRangesOverlap (
        Mmbi->B2hOffset,
        Mmbi->B2hLength,
        Mmbi->RosOffset,
        2U * sizeof (UINT32)
        ) ||
      MmbiRangesOverlap (
        Mmbi->B2hOffset,
        Mmbi->B2hLength,
        Mmbi->RwsOffset,
        2U * sizeof (UINT32)
        ) ||
      MmbiRangesOverlap (
        Mmbi->H2bOffset,
        Mmbi->H2bLength,
        Mmbi->RosOffset,
        2U * sizeof (UINT32)
        ) ||
      MmbiRangesOverlap (
        Mmbi->H2bOffset,
        Mmbi->H2bLength,
        Mmbi->RwsOffset,
        2U * sizeof (UINT32)
        ) ||
      MmbiRangesOverlap (
        Mmbi->RosOffset,
        2U * sizeof (UINT32),
        Mmbi->RwsOffset,
        2U * sizeof (UINT32)
        ))
  {
    return EFI_PROTOCOL_ERROR;
  }

  BmcWritePointer = MmbiReadBe32 (Mmbi->Base + Mmbi->RosOffset) &
                    EC_MMBI_POINTER_MASK;
  BmcReadPointer = MmbiReadBe32 (Mmbi->Base + Mmbi->RosOffset + 4U) &
                   EC_MMBI_POINTER_MASK;
  if ((BmcWritePointer >= Mmbi->B2hLength) ||
      (BmcReadPointer >= Mmbi->H2bLength))
  {
    return EFI_PROTOCOL_ERROR;
  }

  MmbiWriteBe32 (
    Mmbi->Base + Mmbi->RwsOffset + 4U,
    BmcWritePointer | EC_MMBI_READY
    );
  MmbiWriteBe32 (
    Mmbi->Base + Mmbi->RwsOffset,
    BmcReadPointer | EC_MMBI_UP
    );
  return EFI_SUCCESS;
}

STATIC
EFI_STATUS
MmbiSendOnce (
  IN EC_MMBI      *Mmbi,
  IN CONST UINT8  *Data,
  IN UINTN        DataSize
  )
{
  UINT8   Header[4];
  UINT8   Zero;
  UINT32  WritePointer;
  UINT32  ReadPointer;
  UINT32  Occupied;
  UINT32  EncodedLength;
  UINTN   Padding;
  UINTN   PacketSize;
  UINTN   Index;

  if (!MmbiReady (Mmbi)) {
    return EFI_NOT_READY;
  }

  Padding    = (4U - ((sizeof (Header) + DataSize) & 3U)) & 3U;
  PacketSize = sizeof (Header) + DataSize + Padding;
  if (PacketSize > Mmbi->H2bLength - 4U) {
    return EFI_BAD_BUFFER_SIZE;
  }

  WritePointer = MmbiReadBe32 (Mmbi->Base + Mmbi->RwsOffset) &
                 EC_MMBI_POINTER_MASK;
  ReadPointer = MmbiReadBe32 (Mmbi->Base + Mmbi->RosOffset + 4U) &
                EC_MMBI_POINTER_MASK;
  if ((WritePointer >= Mmbi->H2bLength) ||
      (ReadPointer >= Mmbi->H2bLength))
  {
    return EFI_PROTOCOL_ERROR;
  }

  Occupied = RingFilled (WritePointer, ReadPointer, Mmbi->H2bLength);
  if ((Occupied > Mmbi->H2bLength - 4U) ||
      (PacketSize > Mmbi->H2bLength - Occupied - 4U))
  {
    return EFI_NOT_READY;
  }

  EncodedLength = (UINT32)((((PacketSize / 4U) - 1U) << 2) | Padding);
  Header[0]     = (UINT8)(EncodedLength >> 16);
  Header[1]     = (UINT8)(EncodedLength >> 8);
  Header[2]     = (UINT8)EncodedLength;
  Header[3]     = EC_MMBI_PACKET_MCTP;
  RingWrite (
    Mmbi,
    Mmbi->H2bOffset,
    Mmbi->H2bLength,
    WritePointer,
    Header,
    sizeof (Header)
    );
  RingWrite (
    Mmbi,
    Mmbi->H2bOffset,
    Mmbi->H2bLength,
    WritePointer + sizeof (Header),
    Data,
    DataSize
    );
  Zero = 0;
  for (Index = 0; Index < Padding; Index++) {
    RingWrite (
      Mmbi,
      Mmbi->H2bOffset,
      Mmbi->H2bLength,
      WritePointer + sizeof (Header) + DataSize + Index,
      &Zero,
      1U
      );
  }

  MemoryFence ();
  WritePointer = (WritePointer + (UINT32)PacketSize) % Mmbi->H2bLength;
  MmbiWriteBe32 (
    Mmbi->Base + Mmbi->RwsOffset,
    WritePointer | EC_MMBI_UP
    );
  return EFI_SUCCESS;
}

STATIC
EFI_STATUS
MmbiSend (
  IN EC_MMBI      *Mmbi,
  IN CONST UINT8  *Data,
  IN UINTN        DataSize
  )
{
  EFI_STATUS  Status;
  UINTN       Elapsed;

  for (Elapsed = 0; Elapsed < EC_MMBI_SEND_TIMEOUT_US; Elapsed += 1000U) {
    Status = MmbiSendOnce (Mmbi, Data, DataSize);
    if (Status != EFI_NOT_READY) {
      return Status;
    }

    MicroSecondDelay (1000U);
  }

  return EFI_TIMEOUT;
}

STATIC
VOID
MmbiSetB2hReadPointer (
  IN EC_MMBI  *Mmbi,
  IN UINT32   ReadPointer
  )
{
  MemoryFence ();
  MmbiWriteBe32 (
    Mmbi->Base + Mmbi->RwsOffset + sizeof (UINT32),
    ReadPointer | EC_MMBI_READY
    );
}

STATIC
EFI_STATUS
MmbiReceive (
  IN  EC_MMBI  *Mmbi,
  OUT UINT8    *Data,
  IN  UINTN    Capacity,
  OUT UINTN    *DataSize,
  IN  UINTN    TimeoutUs
  )
{
  UINT8   Header[4];
  UINT32  WritePointer;
  UINT32  ReadPointer;
  UINT32  Filled;
  UINT32  EncodedLength;
  UINTN   PacketSize;
  UINTN   Padding;
  UINTN   Elapsed;

  for (Elapsed = 0; Elapsed < TimeoutUs; Elapsed += 1000U) {
    if (!MmbiReady (Mmbi)) {
      MicroSecondDelay (1000U);
      continue;
    }

    WritePointer = MmbiReadBe32 (Mmbi->Base + Mmbi->RosOffset) &
                   EC_MMBI_POINTER_MASK;
    ReadPointer = MmbiReadBe32 (Mmbi->Base + Mmbi->RwsOffset + 4U) &
                  EC_MMBI_POINTER_MASK;
    if ((WritePointer >= Mmbi->B2hLength) ||
        (ReadPointer >= Mmbi->B2hLength))
    {
      return EFI_PROTOCOL_ERROR;
    }

    Filled = RingFilled (WritePointer, ReadPointer, Mmbi->B2hLength);
    if (Filled == 0U) {
      MicroSecondDelay (1000U);
      continue;
    }

    if (Filled < sizeof (Header)) {
      MmbiSetB2hReadPointer (Mmbi, WritePointer);
      return EFI_PROTOCOL_ERROR;
    }

    RingRead (
      Mmbi,
      Mmbi->B2hOffset,
      Mmbi->B2hLength,
      ReadPointer,
      Header,
      sizeof (Header)
      );
    EncodedLength = ((UINT32)Header[0] << 16) |
                    ((UINT32)Header[1] << 8) | Header[2];
    PacketSize = ((EncodedLength >> 2) + 1U) * 4U;
    Padding    = EncodedLength & 3U;
    if (((Header[3] & 0xFU) != EC_MMBI_PACKET_MCTP) ||
        (PacketSize > Filled) ||
        (PacketSize > Mmbi->B2hLength) ||
        (PacketSize < sizeof (Header) + Padding))
    {
      MmbiSetB2hReadPointer (Mmbi, WritePointer);
      return EFI_PROTOCOL_ERROR;
    }

    *DataSize = PacketSize - sizeof (Header) - Padding;
    if (*DataSize > Capacity) {
      ReadPointer = (ReadPointer + (UINT32)PacketSize) % Mmbi->B2hLength;
      MmbiSetB2hReadPointer (Mmbi, ReadPointer);
      return EFI_BUFFER_TOO_SMALL;
    }

    RingRead (
      Mmbi,
      Mmbi->B2hOffset,
      Mmbi->B2hLength,
      ReadPointer + sizeof (Header),
      Data,
      *DataSize
      );
    ReadPointer = (ReadPointer + (UINT32)PacketSize) % Mmbi->B2hLength;
    MmbiSetB2hReadPointer (Mmbi, ReadPointer);
    return EFI_SUCCESS;
  }

  return EFI_TIMEOUT;
}

STATIC EFI_STATUS
ValidateSession (
  EC_PLDM_CONTEXT  *Private
  )
{
  EC_HOST_UPDATE_CHANNEL  Channel;
  EFI_STATUS              Status;

  Status = Private->Mmbi.Host->GetUpdateChannel (
                                 Private->Mmbi.Host,
                                 Private->Mmbi.Session,
                                 &Channel
                                 );
  if (!EFI_ERROR (Status) && ((Channel.Base != Private->Mmbi.Base) ||
                              (Channel.Size != EC_MMBI_SIZE)))
  {
    return EFI_PROTOCOL_ERROR;
  }

  return Status;
}

STATIC
EFI_STATUS
PldmSend (
  IN OUT EC_PLDM_CONTEXT  *Private,
  IN     CONST UINT8      *Pldm,
  IN     UINTN            PldmSize,
  IN     UINT8            Tag
  )
{
  UINT8       Packet[EC_MMBI_MAX_PACKET];
  EFI_STATUS  Status;

  Status = ValidateSession (Private);
  if (EFI_ERROR (Status)) {
    return Status;
  }

  if (PldmSize > sizeof (Packet) - 5U) {
    return EFI_BAD_BUFFER_SIZE;
  }

  Packet[0] = 1U;
  Packet[1] = 0U;
  Packet[2] = 0U;
  Packet[3] = EC_MCTP_SOM | EC_MCTP_EOM | (Tag & 7U);
  if ((Pldm[0] & EC_PLDM_REQUEST) != 0) {
    Packet[3] |= EC_MCTP_TAG_OWNER;
  }

  Packet[4] = EC_MCTP_PLDM;
  CopyMem (Packet + 5U, Pldm, PldmSize);
  return MmbiSend (&Private->Mmbi, Packet, PldmSize + 5U);
}

STATIC
EFI_STATUS
PldmReceive (
  IN OUT EC_PLDM_CONTEXT  *Private,
  OUT    UINT8            *Pldm,
  IN     UINTN            Capacity,
  OUT    UINTN            *PldmSize,
  OUT    UINT8            *Tag,
  IN     UINTN            TimeoutUs
  )
{
  UINT8       Packet[EC_MMBI_MAX_PACKET];
  UINTN       PacketSize;
  EFI_STATUS  Status;

  Status = ValidateSession (Private);
  if (EFI_ERROR (Status)) {
    return Status;
  }

  Status = MmbiReceive (
             &Private->Mmbi,
             Packet,
             sizeof (Packet),
             &PacketSize,
             TimeoutUs
             );
  if (EFI_ERROR (Status)) {
    return Status;
  }

  if ((PacketSize < 8U) || (Packet[0] != 1U) || (Packet[1] != 0U) ||
      (Packet[2] != 0U) ||
      ((Packet[3] & (EC_MCTP_SOM | EC_MCTP_EOM)) !=
       (EC_MCTP_SOM | EC_MCTP_EOM)) ||
      ((Packet[3] & EC_MCTP_PACKET_SEQUENCE) != 0U) ||
      (((Packet[3] & EC_MCTP_TAG_OWNER) != 0U) !=
       ((Packet[5] & EC_PLDM_REQUEST) != 0U)) ||
      (Packet[4] != EC_MCTP_PLDM) || (PacketSize - 5U > Capacity))
  {
    return EFI_PROTOCOL_ERROR;
  }

  *Tag      = Packet[3] & 7U;
  *PldmSize = PacketSize - 5U;
  CopyMem (Pldm, Packet + 5U, *PldmSize);
  return EFI_SUCCESS;
}

STATIC
EFI_STATUS
PldmRequest (
  IN OUT EC_PLDM_CONTEXT  *Private,
  IN     UINT8            Command,
  IN     CONST UINT8      *Payload OPTIONAL,
  IN     UINTN            PayloadSize,
  OUT    UINT8            *Response,
  IN     UINTN            ResponseCapacity,
  OUT    UINTN            *ResponseSize
  )
{
  UINT8       Request[EC_MMBI_MAX_PACKET];
  UINT8       Instance;
  UINT8       Tag;
  UINT8       ResponseTag;
  EFI_STATUS  Status;

  if (PayloadSize > sizeof (Request) - 8U) {
    return EFI_BAD_BUFFER_SIZE;
  }

  Instance   = Private->Instance++ & EC_PLDM_INSTANCE_MASK;
  Tag        = Private->Tag++ & 7U;
  Request[0] = EC_PLDM_REQUEST | Instance;
  Request[1] = EC_PLDM_FW_UPDATE;
  Request[2] = Command;
  if (PayloadSize != 0U) {
    CopyMem (Request + 3U, Payload, PayloadSize);
  }

  Status = PldmSend (Private, Request, PayloadSize + 3U, Tag);
  if (EFI_ERROR (Status)) {
    return Status;
  }

  Status = PldmReceive (
             Private,
             Response,
             ResponseCapacity,
             ResponseSize,
             &ResponseTag,
             EC_PLDM_RESPONSE_TIMEOUT_US
             );
  if (EFI_ERROR (Status)) {
    return Status;
  }

  if ((*ResponseSize < 4U) || (ResponseTag != Tag) ||
      (Response[0] != Instance) || (Response[1] != EC_PLDM_FW_UPDATE) ||
      (Response[2] != Command))
  {
    return EFI_PROTOCOL_ERROR;
  }

  return (Response[3] == EC_PLDM_SUCCESS) ? EFI_SUCCESS : EFI_DEVICE_ERROR;
}

STATIC
EFI_STATUS
PldmWaitDeviceRequest (
  IN OUT EC_PLDM_CONTEXT  *Private,
  OUT    UINT8            *Request,
  OUT    UINTN            *RequestSize,
  OUT    UINT8            *Tag
  )
{
  EFI_STATUS  Status;

  Status = PldmReceive (
             Private,
             Request,
             EC_MMBI_MAX_PACKET,
             RequestSize,
             Tag,
             EC_PLDM_FD_TIMEOUT_US
             );
  if (EFI_ERROR (Status)) {
    return Status;
  }

  if ((*RequestSize < 3U) || ((Request[0] & EC_PLDM_REQUEST) == 0) ||
      (Request[1] != EC_PLDM_FW_UPDATE))
  {
    return EFI_PROTOCOL_ERROR;
  }

  return EFI_SUCCESS;
}

STATIC
EFI_STATUS
PldmRespondDevice (
  IN OUT EC_PLDM_CONTEXT  *Private,
  IN     CONST UINT8      *Request,
  IN     UINT8            Tag,
  IN     CONST UINT8      *Payload,
  IN     UINTN            PayloadSize
  )
{
  UINT8  Response[EC_MMBI_MAX_PACKET];

  if (PayloadSize > sizeof (Response) - 8U) {
    return EFI_BAD_BUFFER_SIZE;
  }

  Response[0] = Request[0] & EC_PLDM_INSTANCE_MASK;
  Response[1] = EC_PLDM_FW_UPDATE;
  Response[2] = Request[2];
  CopyMem (Response + 3U, Payload, PayloadSize);
  return PldmSend (Private, Response, PayloadSize + 3U, Tag);
}

STATIC
EFI_STATUS
ReportProgress (
  IN EFI_FIRMWARE_MANAGEMENT_UPDATE_IMAGE_PROGRESS  Progress,
  IN OUT BOOLEAN                                    *Enabled,
  IN UINTN                                          Completion
  )
{
  EFI_STATUS  Status;

  if ((Progress != NULL) && *Enabled) {
    Status = Progress (Completion);
    if (EFI_ERROR (Status)) {
      *Enabled = FALSE;
      return EFI_ABORTED;
    }
  }

  return EFI_SUCCESS;
}

STATIC
EFI_STATUS
PldmCancelUpdate (
  IN OUT EC_PLDM_CONTEXT  *Private
  )
{
  UINT8  Response[32];
  UINTN  ResponseSize;

  return PldmRequest (
           Private,
           EC_PLDM_CANCEL_UPDATE,
           NULL,
           0,
           Response,
           sizeof (Response),
           &ResponseSize
           );
}

STATIC
EFI_STATUS
PldmUpdate (
  IN OUT EC_PLDM_CONTEXT                                *Private,
  IN     CONST UINT8                                    *Image,
  IN     UINTN                                          ImageSize,
  IN     UINT32                                         ComparisonStamp,
  IN     BOOLEAN                                        ForceUpdate,
  IN     CONST CHAR8                                    *Version,
  IN     UINT8                                          VersionLength,
  IN     EFI_FIRMWARE_MANAGEMENT_UPDATE_IMAGE_PROGRESS  Progress
  )
{
  STATIC CONST UINT8    PackageMagic[8] = {
    'K', '3', 'E', 'C', 'F', 'W', '0', '1'
  };
  UINT8                 Payload[EC_MMBI_MAX_PACKET];
  UINT8                 Response[EC_MMBI_MAX_PACKET];
  UINT8                 Request[EC_MMBI_MAX_PACKET];
  UINT8                 Digest[SHA256_DIGEST_SIZE];
  UINT8                 Tag;
  UINTN                 ResponseSize;
  UINTN                 RequestSize;
  UINTN                 DeviceRequestCount;
  UINT32                Offset;
  UINT32                Count;
  UINTN                 DataCount;
  EFI_STATUS            Status;
  EFI_STATUS            CancelStatus;
  BOOLEAN               ProgressEnabled;
  BOOLEAN               UpdateStarted;
  EC_PLDM_UPDATE_STAGE  Stage;

  ProgressEnabled    = TRUE;
  UpdateStarted      = FALSE;
  DeviceRequestCount = 0U;
  Stage              = EcPldmStageTransfer;
  Status             = ReportProgress (Progress, &ProgressEnabled, 1U);
  if (EFI_ERROR (Status)) {
    return Status;
  }

  if (!Sha256HashAll (Image, ImageSize, Digest)) {
    return EFI_DEVICE_ERROR;
  }

  ZeroMem (Payload, sizeof (Payload));
  WriteLe32 (Payload, EC_PLDM_TRANSFER_SIZE);
  WriteLe16 (Payload + 4U, 1U);
  Payload[6] = 1U;
  WriteLe16 (Payload + 7U, EC_PLDM_PACKAGE_DATA_SIZE);
  Payload[9]  = 1U;
  Payload[10] = VersionLength;
  CopyMem (Payload + 11U, Version, VersionLength);
  UpdateStarted = TRUE; // A lost reply may still have opened a device session.
  Status        = PldmRequest (
                    Private,
                    EC_PLDM_REQUEST_UPDATE,
                    Payload,
                    11U + VersionLength,
                    Response,
                    sizeof (Response),
                    &ResponseSize
                    );
  if (EFI_ERROR (Status)) {
    goto Error;
  }

  Status = ReportProgress (Progress, &ProgressEnabled, 3U);
  if (EFI_ERROR (Status)) {
    goto Error;
  }

  if ((ResponseSize < 7U) || (Response[6] > 2U) ||
      ((Response[6] == 2U) &&
       ((ResponseSize < 9U) ||
        (ReadLe16 (Response + 7U) < EC_PLDM_PACKAGE_DATA_SIZE))))
  {
    Status = EFI_PROTOCOL_ERROR;
    goto Error;
  }

  if (Response[6] != 0U) {
    Status = PldmWaitDeviceRequest (Private, Request, &RequestSize, &Tag);
    if (EFI_ERROR (Status) || (Request[2] != EC_PLDM_GET_PACKAGE_DATA) ||
        (RequestSize != 8U))
    {
      Status = EFI_PROTOCOL_ERROR;
      goto Error;
    }

    ZeroMem (Payload, 6U + EC_PLDM_PACKAGE_DATA_SIZE);
    Payload[0] = EC_PLDM_SUCCESS;
    Payload[5] = EC_PLDM_TRANSFER_START_END;
    CopyMem (Payload + 6U, PackageMagic, sizeof (PackageMagic));
    WriteLe16 (Payload + 14U, 1U);
    WriteLe16 (Payload + 16U, EC_PLDM_PACKAGE_DATA_SIZE);
    WriteLe32 (Payload + 18U, (UINT32)ImageSize);
    CopyMem (Payload + 22U, Digest, sizeof (Digest));
    Status = PldmRespondDevice (
               Private,
               Request,
               Tag,
               Payload,
               6U + EC_PLDM_PACKAGE_DATA_SIZE
               );
    if (EFI_ERROR (Status)) {
      goto Error;
    }
  }

  ZeroMem (Payload, sizeof (Payload));
  Payload[0] = EC_PLDM_TRANSFER_START_END;
  WriteLe16 (Payload + 1U, 0x000AU);
  WriteLe16 (Payload + 3U, 1U);
  Payload[5] = 0U;
  WriteLe32 (Payload + 6U, ComparisonStamp);
  Payload[10] = 1U;
  Payload[11] = VersionLength;
  CopyMem (Payload + 12U, Version, VersionLength);
  Status = PldmRequest (
             Private,
             EC_PLDM_PASS_COMPONENT_TABLE,
             Payload,
             12U + VersionLength,
             Response,
             sizeof (Response),
             &ResponseSize
             );
  if (EFI_ERROR (Status)) {
    goto Error;
  }

  if ((ResponseSize < 6U) ||
      ((Response[4] == 0U) && (Response[5] != 0U)) ||
      ((Response[4] == 1U) &&
       (!ForceUpdate || ((Response[5] != 1U) && (Response[5] != 2U)))) ||
      (Response[4] > 1U))
  {
    Status = EFI_ABORTED;
    goto Error;
  }

  ZeroMem (Payload, sizeof (Payload));
  WriteLe16 (Payload, 0x000AU);
  WriteLe16 (Payload + 2U, 1U);
  Payload[4] = 0U;
  WriteLe32 (Payload + 5U, ComparisonStamp);
  WriteLe32 (Payload + 9U, (UINT32)ImageSize);
  WriteLe32 (Payload + 13U, ForceUpdate ? EC_PLDM_FORCE_UPDATE : 0U);
  Payload[17] = 1U;
  Payload[18] = VersionLength;
  CopyMem (Payload + 19U, Version, VersionLength);
  Status = PldmRequest (
             Private,
             EC_PLDM_UPDATE_COMPONENT,
             Payload,
             19U + VersionLength,
             Response,
             sizeof (Response),
             &ResponseSize
             );
  if (EFI_ERROR (Status) || (ResponseSize < 12U) ||
      (Response[4] != 0U))
  {
    Status = EFI_ABORTED;
    goto Error;
  }

  for ( ; ;) {
    if (DeviceRequestCount++ >= EC_PLDM_MAX_DEVICE_REQUESTS) {
      Status = EFI_TIMEOUT;
      goto Error;
    }

    Status = PldmWaitDeviceRequest (Private, Request, &RequestSize, &Tag);
    if (EFI_ERROR (Status)) {
      goto Error;
    }

    Payload[0] = EC_PLDM_SUCCESS;
    switch (Request[2]) {
      case EC_PLDM_REQUEST_FW_DATA:
        if ((Stage != EcPldmStageTransfer) || (RequestSize != 11U)) {
          Status = EFI_PROTOCOL_ERROR;
          goto Error;
        }

        Offset = ReadLe32 (Request + 3U);
        Count  = ReadLe32 (Request + 7U);
        if ((Count < EC_PLDM_BASELINE_TRANSFER_SIZE) ||
            (Count > EC_PLDM_TRANSFER_SIZE))
        {
          Payload[0] = EC_PLDM_INVALID_TRANSFER_LENGTH;
          Status     = PldmRespondDevice (
                         Private,
                         Request,
                         Tag,
                         Payload,
                         1U
                         );
          break;
        }

        if ((Offset >= ImageSize) ||
            (Count > ImageSize + EC_PLDM_BASELINE_TRANSFER_SIZE - Offset))
        {
          Payload[0] = EC_PLDM_DATA_OUT_OF_RANGE;
          Status     = PldmRespondDevice (
                         Private,
                         Request,
                         Tag,
                         Payload,
                         1U
                         );
          break;
        }

        DataCount = MIN ((UINTN)Count, ImageSize - Offset);
        ZeroMem (Payload + 1U, Count);
        CopyMem (Payload + 1U, Image + Offset, DataCount);
        Status = PldmRespondDevice (
                   Private,
                   Request,
                   Tag,
                   Payload,
                   Count + 1U
                   );
        if (!EFI_ERROR (Status)) {
          Status = ReportProgress (
                     Progress,
                     &ProgressEnabled,
                     5U + ((Offset + DataCount) * 85U / ImageSize)
                     );
        }

        break;

      case EC_PLDM_TRANSFER_COMPLETE:
        if ((Stage != EcPldmStageTransfer) || (RequestSize != 4U) ||
            (Request[3] != EC_PLDM_SUCCESS))
        {
          Status = EFI_PROTOCOL_ERROR;
          goto Error;
        }

        Stage = EcPldmStageVerify;
        goto RespondCompletion;

      case EC_PLDM_VERIFY_COMPLETE:
        if ((Stage != EcPldmStageVerify) || (RequestSize != 4U) ||
            (Request[3] != EC_PLDM_SUCCESS))
        {
          Status = EFI_PROTOCOL_ERROR;
          goto Error;
        }

        Stage = EcPldmStageApply;
        goto RespondCompletion;

      case EC_PLDM_APPLY_COMPLETE:
        if ((Stage != EcPldmStageApply) || (RequestSize != 6U) ||
            (Request[3] > 1U))
        {
          Status = EFI_PROTOCOL_ERROR;
          goto Error;
        }

RespondCompletion:
        Status = PldmRespondDevice (
                   Private,
                   Request,
                   Tag,
                   Payload,
                   1U
                   );
        if (!EFI_ERROR (Status) &&
            (Request[2] == EC_PLDM_APPLY_COMPLETE))
        {
          goto Activate;
        }

        break;

      default:
        Status = EFI_PROTOCOL_ERROR;
        goto Error;
    }

    if (EFI_ERROR (Status)) {
      goto Error;
    }
  }

Activate:
  ReportProgress (Progress, &ProgressEnabled, 95U);
  Payload[0] = 1U;
  Status     = PldmRequest (
                 Private,
                 EC_PLDM_ACTIVATE_FW,
                 Payload,
                 1U,
                 Response,
                 sizeof (Response),
                 &ResponseSize
                 );
  if (EFI_ERROR (Status)) {
    goto Error;
  }

  return EFI_SUCCESS; // The public wrapper verifies active firmware after reset.

Error:
  // VERIFY_COMPLETE acknowledgement can start storage apply. Never send a
  // cancellation once apply may be in flight, even after a transport error.
  if (UpdateStarted && (Stage != EcPldmStageApply)) {
    CancelStatus = PldmCancelUpdate (Private);
    if (EFI_ERROR (CancelStatus)) {
      DEBUG ((
        DEBUG_WARN,
        "EcPldmUpdateLib: CancelUpdate failed after update error %r: %r\n",
        Status,
        CancelStatus
        ));
    }
  }

  return Status;
}

STATIC EFI_STATUS
GetFirmwareInfo (
  EC_PLDM_CONTEXT   *Private,
  EC_FIRMWARE_INFO  *Info
  )
{
  UINT8       Response[EC_MMBI_MAX_PACKET];
  UINTN       Size;
  UINTN       ActiveLength;
  UINTN       PendingLength;
  UINTN       Entry;
  UINTN       Index;
  UINTN       ComponentActiveLength;
  UINTN       ComponentPendingLength;
  EFI_STATUS  Status;

  ZeroMem (Info, sizeof (*Info));
  Status = PldmRequest (
             Private,
             EC_PLDM_GET_FW_PARAMETERS,
             NULL,
             0,
             Response,
             sizeof (Response),
             &Size
             );
  if (EFI_ERROR (Status)) {
    return Status;
  }

  if (Size < EC_PLDM_FW_PARAMS_MIN_SIZE) {
    return EFI_PROTOCOL_ERROR;
  }

  ActiveLength  = Response[EC_PLDM_FW_PARAMS_ACTIVE_LENGTH];
  PendingLength = Response[EC_PLDM_FW_PARAMS_PENDING_LENGTH];
  Entry         = EC_PLDM_FW_PARAMS_STRINGS + ActiveLength + PendingLength;
  if ((ReadLe16 (Response + EC_PLDM_FW_PARAMS_COMPONENTS) != 1) ||
      (Response[EC_PLDM_FW_PARAMS_ACTIVE_TYPE] != EC_PLDM_STRING_ASCII) ||
      (ActiveLength == 0) || (ActiveLength >= EC_FW_VERSION_NAME_LENGTH) ||
      ((PendingLength != 0) &&
       (Response[EC_PLDM_FW_PARAMS_PENDING_TYPE] != EC_PLDM_STRING_ASCII)) ||
      (Entry > Size) || (EC_PLDM_COMPONENT_ENTRY_SIZE > Size - Entry))
  {
    return EFI_PROTOCOL_ERROR;
  }

  if ((ReadLe16 (Response + Entry) != 0x000A) ||
      (ReadLe16 (Response + Entry + 2) != 1) || (Response[Entry + 4] != 0) ||
      (Response[Entry + 9] != EC_PLDM_STRING_ASCII))
  {
    return EFI_UNSUPPORTED;
  }

  ComponentActiveLength  = Response[Entry + 10];
  ComponentPendingLength = Response[Entry + 24];
  if ((ComponentActiveLength == 0) ||
      (ComponentActiveLength != ActiveLength) ||
      (ComponentActiveLength + ComponentPendingLength > Size - Entry - EC_PLDM_COMPONENT_ENTRY_SIZE) ||
      (CompareMem (
         Response + EC_PLDM_FW_PARAMS_STRINGS,
         Response + Entry + EC_PLDM_COMPONENT_ENTRY_SIZE,
         ActiveLength
         ) != 0))
  {
    return EFI_PROTOCOL_ERROR;
  }

  for (Index = 0; Index < ActiveLength; Index++) {
    if ((Response[EC_PLDM_FW_PARAMS_STRINGS + Index] < 0x20) ||
        (Response[EC_PLDM_FW_PARAMS_STRINGS + Index] > 0x7E))
    {
      return EFI_PROTOCOL_ERROR;
    }

    Info->VersionName[Index] = Response[EC_PLDM_FW_PARAMS_STRINGS + Index];
  }

  Info->Version           = ReadLe32 (Response + Entry + EC_PLDM_COMPONENT_STAMP_OFFSET);
  Info->ActivationMethods = ReadLe16 (Response + Entry + 33);
  return EFI_SUCCESS;
}

STATIC VOID
InitContext (
  EC_PLDM_CONTEXT            *Private,
  SPACEMIT_EC_HOST_PROTOCOL  *Host,
  EC_HOST_SESSION            *Session
  )
{
  ZeroMem (Private, sizeof (*Private));
  Private->Mmbi.Host    = Host;
  Private->Mmbi.Session = Session;
}

EFI_STATUS EFIAPI
EcPldmGetFirmwareInfo (
  SPACEMIT_EC_HOST_PROTOCOL  *Host,
  CONST EC_HOST_SESSION      *Session,
  EC_FIRMWARE_INFO           *Info
  )
{
  EC_PLDM_CONTEXT  Private;
  EFI_STATUS       Status;

  if ((Host == NULL) || (Session == NULL) || (Info == NULL)) {
    return EFI_INVALID_PARAMETER;
  }

  InitContext (&Private, Host, (EC_HOST_SESSION *)Session);
  Status = MmbiAttach (&Private.Mmbi);
  if (!EFI_ERROR (Status)) {
    Status = GetFirmwareInfo (&Private, Info);
  }

  return Status;
}

STATIC CHAR8
HexDigit (
  UINT8  V
  )
{
  return "0123456789ABCDEF"[V & 15];
}

EFI_STATUS EFIAPI
EcPldmUpdateFirmware (
  SPACEMIT_EC_HOST_PROTOCOL                      *Host,
  EC_HOST_SESSION                                *Session,
  CONST VOID                                     *Image,
  UINTN                                          ImageSize,
  UINT32                                         FirmwareVersion,
  EFI_FIRMWARE_MANAGEMENT_UPDATE_IMAGE_PROGRESS  Progress,
  CHAR16                                         **AbortReason
  )
{
  EC_PLDM_CONTEXT   Private;
  EC_FIRMWARE_INFO  Info;
  EFI_STATUS        Status;
  CHAR8             Version[7];
  UINTN             Attempt;
  CHAR16            ExpectedName[7];
  BOOLEAN           ForceUpdate;

  if ((Host == NULL) || (Session == NULL) || (Image == NULL) || (AbortReason == NULL) ||
      (ImageSize < 0x40) || (ImageSize > EC_HOST_MAX_IMAGE_SIZE) || ((ImageSize & 3) != 0) ||
      ((FirmwareVersion & 0xFFFF0000U) != 0))
  {
    return EFI_INVALID_PARAMETER;
  }

  *AbortReason = NULL;
  InitContext (&Private, Host, Session);
  Status = MmbiAttach (&Private.Mmbi);
  if (!EFI_ERROR (Status)) {
    Status = GetFirmwareInfo (&Private, &Info);
  }

  if (EFI_ERROR (Status)) {
    goto Error;
  }

  // DMTF ComponentActivationMethods bit 1: self-contained activation.
  // Reject incompatible activation before RequestUpdate can acquire/erase flash.
  if ((Info.ActivationMethods & BIT1) == 0) {
    Status = EFI_UNSUPPORTED;
    goto Error;
  }

  Version[0] = 'V';
  Version[1] = HexDigit ((UINT8)(FirmwareVersion >> 12));
  Version[2] = HexDigit ((UINT8)(FirmwareVersion >> 8));
  Version[3] = '.';
  Version[4] = HexDigit ((UINT8)(FirmwareVersion >> 4));
  Version[5] = HexDigit ((UINT8)FirmwareVersion);
  Version[6] = 0;
  for (Attempt = 0; Attempt < ARRAY_SIZE (ExpectedName); Attempt++) {
    ExpectedName[Attempt] = (CHAR16)Version[Attempt];
  }

  // FmpDxe already authenticated the capsule and checked the version floor.
  // Use PLDM Force Update for an equal or older component comparison stamp.
  ForceUpdate = (FirmwareVersion <= Info.Version);
  Status      = PldmUpdate (&Private, Image, ImageSize, FirmwareVersion, ForceUpdate, Version, 6, Progress);
  if (EFI_ERROR (Status)) {
    goto Error;
  }

  // ActivateFirmware is only an acknowledgement. Reacquire a session after
  // EC reset and query the running image; no target version is cached here.
  MicroSecondDelay (100000);
  DEBUG ((DEBUG_INFO, "EcPldmUpdateLib: activation acknowledged; waiting for running EC\n"));
  Status = Host->RecoverUpdate (Host, Session);
  if (EFI_ERROR (Status)) {
    goto Error;
  }

  for (Attempt = 0; Attempt < 8; Attempt++) {
    InitContext (&Private, Host, Session);
    Status = MmbiAttach (&Private.Mmbi);
    if (!EFI_ERROR (Status)) {
      Status = GetFirmwareInfo (&Private, &Info);
    }

    if (!EFI_ERROR (Status) && (Info.Version == FirmwareVersion) &&
        (StrCmp (Info.VersionName, ExpectedName) == 0))
    {
      DEBUG ((DEBUG_INFO, "EcPldmUpdateLib: observed active version %s (0x%08x)\n", Info.VersionName, Info.Version));
      return EFI_SUCCESS;
    }

    MicroSecondDelay (100000);
    // Legacy EC may have acknowledged 0xAC immediately before resetting.
    // Only the actual observed new image can turn this operation into success.
    if (EFI_ERROR (Status)) {
      Status = Host->RecoverUpdate (Host, Session);
      if (EFI_ERROR (Status)) {
        break;
      }
    }
  }

  Status = EFI_DEVICE_ERROR;
Error:
  *AbortReason = AllocateCopyPool (
                   sizeof (L"EC update or active-version verification failed"),
                   L"EC update or active-version verification failed"
                   );
  return Status;
}
