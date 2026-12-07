/** @file
 *
 *  SpacemiT eSPI host controller protocol.
 *
 *  Copyright (c) 2026, SpacemiT Co., Ltd. All rights reserved.
 *
 *  SPDX-License-Identifier: BSD-2-Clause-Patent
 *
 **/

#ifndef SPACEMIT_ESPI_PROTOCOL_H_
#define SPACEMIT_ESPI_PROTOCOL_H_

#include <Uefi.h>

#define SPACEMIT_ESPI_PROTOCOL_REVISION  0x00010001ULL

#define SPACEMIT_ESPI_PROTOCOL_GUID  \
  { 0x9e8a4f21, 0x3b6c, 0x4d0a, { 0xa1, 0x77, 0x2c, 0x55, 0x6d, 0x9b, 0xe3, 0x14 } }

typedef struct _SPACEMIT_ESPI_PROTOCOL SPACEMIT_ESPI_PROTOCOL;

/**
  Read a byte from the eSPI host I/O window.

  @param[in]  This   Protocol instance.
  @param[in]  Port   I/O port offset, for example 0x66 for EC_SC. Port must be
                     smaller than the platform eSPI I/O-window size.
  @param[out] Value  Value read; set to 0xFF on a response error.

  @retval EFI_SUCCESS            Value read.
  @retval EFI_INVALID_PARAMETER  This/Value is NULL or Port is out of range.
  @retval EFI_NOT_READY          The slave link has not been negotiated.
  @retval EFI_DEVICE_ERROR       The eSPI cycle completed with an error.
**/
typedef
EFI_STATUS
(EFIAPI *SPACEMIT_ESPI_IO_READ8)(
  IN  SPACEMIT_ESPI_PROTOCOL  *This,
  IN  UINT16                   Port,
  OUT UINT8                    *Value
  );

/**
  Write a byte to the eSPI host I/O window.

  This is a posted write. EFI_SUCCESS means that the host write cycle was
  submitted after the link and port checks; it does not confirm that the
  slave consumed or acted on the byte. A later asynchronous controller error
  cannot be attributed reliably to this individual write.

  @param[in] This   Protocol instance.
  @param[in] Port   I/O port offset. Port must be smaller than the platform
                    eSPI I/O-window size.
  @param[in] Value  Value to write.

  @retval EFI_SUCCESS            Write cycle submitted.
  @retval EFI_INVALID_PARAMETER  This is NULL or Port is out of range.
  @retval EFI_NOT_READY          The slave link has not been negotiated.
**/
typedef
EFI_STATUS
(EFIAPI *SPACEMIT_ESPI_IO_WRITE8)(
  IN  SPACEMIT_ESPI_PROTOCOL  *This,
  IN  UINT16                   Port,
  IN  UINT8                    Value
  );

/**
  Report whether the eSPI link and peripheral channel are ready.

  @param[in] This  Protocol instance.

  @retval TRUE   Link negotiation completed and the peripheral channel is ready.
  @retval FALSE  This is NULL or the link is not ready.
**/
typedef
BOOLEAN
(EFIAPI *SPACEMIT_ESPI_LINK_READY)(
  IN SPACEMIT_ESPI_PROTOCOL  *This
  );

/**
  Re-run the controller bring-up sequence (clocks, pins, link negotiation).

  @param[in] This  Protocol instance.

  @retval EFI_SUCCESS            The link was recovered.
  @retval EFI_INVALID_PARAMETER  This is NULL.
  @retval EFI_NOT_READY          The slave did not become ready.
  @retval EFI_NOT_FOUND          A required clock or pin-control resource was not found.
  @retval EFI_UNSUPPORTED        A required clock operation is unsupported.
  @retval EFI_DEVICE_ERROR       Controller setup or link negotiation failed.
**/
typedef
EFI_STATUS
(EFIAPI *SPACEMIT_ESPI_RECOVER)(
  IN SPACEMIT_ESPI_PROTOCOL  *This
  );

/**
  Return the raw 32-bit slave general-capabilities word from the most recent
  successful link negotiation (ESPI_SLAVE_GEN_CFG).

  @param[in]  This          Protocol instance.
  @param[out] Capabilities  Raw slave general-capabilities word.

  @retval EFI_SUCCESS            Capabilities returned.
  @retval EFI_INVALID_PARAMETER  This or Capabilities is NULL.
  @retval EFI_NOT_READY          The link has not been negotiated successfully.
**/
typedef
EFI_STATUS
(EFIAPI *SPACEMIT_ESPI_GET_SLAVE_CAPS)(
  IN  SPACEMIT_ESPI_PROTOCOL  *This,
  OUT UINT32                   *Capabilities
  );

struct _SPACEMIT_ESPI_PROTOCOL {
  UINT64                          Revision;
  SPACEMIT_ESPI_IO_READ8          IoRead8;
  SPACEMIT_ESPI_IO_WRITE8         IoWrite8;
  SPACEMIT_ESPI_LINK_READY        LinkReady;
  SPACEMIT_ESPI_RECOVER           Recover;
  SPACEMIT_ESPI_GET_SLAVE_CAPS    GetSlaveCaps;
  // Register programming only. The ACPI client decides whether and when to
  // call this; the controller driver never selects the system interface.
  SPACEMIT_ESPI_RECOVER           PrepareNativeHandoff;
};

extern EFI_GUID  gSpacemitEspiProtocolGuid;

#endif /* SPACEMIT_ESPI_PROTOCOL_H_ */
