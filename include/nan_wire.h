#pragma once
#include <stddef.h>
#include <stdint.h>

/* The pointer is native width, unlike the little-endian wire header. */
typedef struct RecoveredNanTlv
{
    uint16_t type;
    uint16_t length;
    const uint8_t *value;
} RecoveredNanTlv;

uint16_t
NanToFirmwareType_10003b04(uint16_t type);
uint16_t
FirmwareToNanType_10003f1c(uint16_t type);
uint16_t
NanStatus_10006378(uint16_t status);
int
NanIsResponse_10006b64(uint16_t message_id);
/* Recovered fixed-size and raw cases of the request dispatcher 10006ff8. */
int
NanBuildRequest(uint16_t selector,
                const uint8_t *request,
                size_t request_size,
                uint8_t *output,
                size_t capacity,
                size_t *written);
int
NanBuildComplexRequest(uint16_t selector,
                       const uint8_t *request,
                       size_t request_size,
                       uint8_t *output,
                       size_t capacity,
                       size_t *written);
size_t
NanEventSize(uint16_t id);
int
NanTranslateEvent(uint16_t id,
                  uint8_t *input,
                  size_t size,
                  uint32_t reported_size,
                  uint8_t *output,
                  size_t capacity,
                  size_t *written);

/* Checked adapters: original helpers did not receive buffer capacities. */
int
NanReadTlvChecked(const uint8_t *wire,
                  size_t available,
                  RecoveredNanTlv *tlv,
                  size_t *consumed);
int
NanWriteTlvChecked(const RecoveredNanTlv *tlv,
                   uint8_t *wire,
                   size_t capacity,
                   size_t *written);
int
NanWriteTranslatedTlv(uint16_t type,
                      uint16_t length,
                      const uint8_t *value,
                      uint8_t *wire,
                      size_t capacity,
                      size_t *written);
uint32_t
NanConnectivityFlags_10004488(const uint8_t flags[7]);
void
NanSocialChannels_10004588(const uint8_t input[9],
                           uint32_t output[3]);
/* Implements 100064bc's twelve known cases; false means invalid or unknown. */
int
NanTranslateFixedResponse(uint16_t message_id,
                          const uint8_t *input,
                          size_t input_size,
                          uint8_t *output,
                          size_t output_size);
