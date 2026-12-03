#include "nan_wire.h"

static uint16_t
load16(const uint8_t *p)
{
    return (uint16_t)((uint16_t)p[0] | ((uint16_t)p[1] << 8));
}

static uint32_t
load32(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static void
store16(uint8_t *p,
        uint16_t n)
{
    p[0] = (uint8_t)n;
    p[1] = (uint8_t)(n >> 8);
}

/*++

Routine Description:

    Translate a NAN request selector and bounded input into firmware wire bytes.

Arguments:

    selector and request identify the input; output, capacity and written describe the
    destination.

Return Value:

    Nonzero on success; zero for unsupported or invalid input.

--*/

int
NanBuildRequest(uint16_t selector,
                const uint8_t *request,
                size_t request_size,
                uint8_t *output,
                size_t capacity,
                size_t *written)
{
    uint16_t header;
    size_t length, i;
    if (!request || !output || !written || request_size < 8)
    {
        return 0;
    }
    if (selector == 0 || selector == 2 || selector == 5 || selector == 8)
    {
        return NanBuildComplexRequest(selector, request, request_size, output, capacity, written);
    }
    switch (selector)
    {
    case 1:
        header = 0x181;
        length = 8;
        break;
    case 3:
        header = 0x051;
        length = 8;
        break;
    case 4:
        if (request_size < 25 || load16(request + 23) > 65505)
        {
            return 0;
        }
        length = 26 + (load16(request + 23) ? 4 + (size_t)load16(request + 23) : 0);
        if ((size_t)(load16(request + 23) < 1024 ? load16(request + 23) : 1024) > request_size - 25)
        {
            return 0;
        }
        header = 0x111;
        break;
    case 6:
        header = 0x0b1;
        length = 8;
        break;
    case 7:
        header = 0x141;
        length = 12;
        if (request_size < 13)
        {
            return 0;
        }
        break;
    case 9:
        header = 0x1b1;
        length = 20;
        if (request_size < 19)
        {
            return 0;
        }
        break;
    case 10:
        header = 0x1e1;
        if (request_size < 20 || load32(request + 16) > 65519 ||
            (size_t)load32(request + 16) > request_size - 20)
        {
            return 0;
        }
        length = 16 + (size_t)load32(request + 16);
        break;
    case 99:
        length = load16(request + 2);
        if (length > request_size - 8 || length > capacity)
        {
            return 0;
        }
        for (i = 0; i < length; ++i)
        {
            output[i] = request[8 + i];
        }
        *written = length;
        return 1;
    default:
        return 0;
    }
    if (capacity < length)
    {
        return 0;
    }
    for (i = 0; i < length; ++i)
    {
        output[i] = 0;
    }
    store16(output, header);
    store16(output + 2, (uint16_t)length);
    store16(output + 4, load16(request + 4));
    store16(output + 6, load16(request + 6));
    if (selector == 4)
    {
        uint16_t data_length = load16(request + 23);
        uint16_t copied = data_length < 1024 ? data_length : 1024;
        for (i = 0; i < 4; ++i)
        {
            output[8 + i] = request[8 + i];
        }
        output[12] = (uint8_t)((load32(request + 18) & 15) |
                               ((request[22] & 1 || request[22] == 2) ? 16 : 0));
        store16(output + 16, 0x2002);
        store16(output + 18, 6);
        for (i = 0; i < 6; ++i)
        {
            output[20 + i] = request[12 + i];
        }
        if (data_length)
        {
            store16(output + 26, request[22] == 1 ? 5 : 4);
            store16(output + 28, copied);
            for (i = 0; i < copied; ++i)
            {
                output[30 + i] = request[25 + i];
            }
        }
    }
    else if (selector == 7)
    {
        output[8] = request[8];
        output[9] = request[12] & 1;
    }
    else if (selector == 9)
    {
        store16(output + 8, 0x4000);
        store16(output + 10, 8);
        output[12] =
            (uint8_t)((request[12] & 1) | ((request[13] & 1) << 1) | ((request[14] & 1) << 2));
        for (i = 0; i < 4; ++i)
        {
            output[16 + i] = request[15 + i];
        }
    }
    else if (selector == 10)
    {
        uint32_t flags = (uint32_t)(request[8] & 1) | ((uint32_t)(request[9] & 1) << 1) |
                         ((uint32_t)(request[10] & 1) << 2) | ((uint32_t)(request[11] & 1) << 3) |
                         (load32(request + 12) << 8);
        store16(output + 8, 6);
        store16(output + 10, (uint16_t)(length - 12));
        output[12] = (uint8_t)flags;
        output[13] = (uint8_t)(flags >> 8);
        output[14] = (uint8_t)(flags >> 16);
        output[15] = (uint8_t)(flags >> 24);
        for (i = 0; i < length - 16; ++i)
        {
            output[16 + i] = request[20 + i];
        }
    }
    *written = length;
    return 1;
}

uint16_t
NanToFirmwareType_10003b04(uint16_t t)
{
    static const uint16_t block[] = {0x1006, 0x100c, 0xffff, 0x1003, 0x1004, 0x100d,
                                     0x101c, 0x100e, 0x101d, 0x101e, 0x100f, 0x1010,
                                     0x1005, 0x1021, 0x101f, 0x1020};
    if (t < 5 || (t >= 0x1fff && t < 0x3000))
    {
        return t;
    }
    if (t >= 0x1000 && t <= 0x100f)
    {
        return block[t - 0x1000];
    }
    if (t >= 0x7594 && t <= 0x7596)
    {
        return (uint16_t)(t - 0x6594);
    }
    if (t >= 0x7597 && t <= 0x759b)
    {
        return (uint16_t)(t - 0x6590);
    }
    if (t >= 0x759c && t <= 0x75a6)
    {
        return (uint16_t)(t - 0x658b);
    }
    switch (t)
    {
    case 6:
        return 5;
    case 0x0fff:
        return 0x0fff;
    case 0x3004:
        return 0x2001;
    case 0x3fff:
        return 0x2fff;
    case 30000:
        return 6;
    case 0x7531:
        return 7;
    case 0x7532:
        return 8;
    case 0x7533:
        return 9;
    case 0x7534:
        return 10;
    case 0x75f8:
        return 0x2002;
    case 0x75f9:
        return 0x2003;
    case 0x75fb:
        return 0x2005;
    case 0x765c:
        return 0x4000;
    default:
        return 0xffff;
    }
}

uint16_t
FirmwareToNanType_10003f1c(uint16_t t)
{
    static const uint16_t block[] = {0x7594, 0x7595, 0x7596, 0x1003, 0x1004, 0x100c, 0x1000,
                                     0x7597, 0x7598, 0x7599, 0x759a, 0x759b, 0x1001, 0x1005,
                                     0x1007, 0x100a, 0x100b, 0x759c, 0x759d, 0x759e, 0x759f,
                                     0x75a0, 0x75a1, 0x75a2, 0x75a3, 0x75a4, 0x75a5, 0x75a6};
    if (t < 5 || t >= 0x7fff)
    {
        return t;
    }
    if (t >= 0x1000 && t <= 0x101b)
    {
        return block[t - 0x1000];
    }
    switch (t)
    {
    case 5:
        return 6;
    case 6:
        return 30000;
    case 7:
        return 0x7531;
    case 8:
        return 0x7532;
    case 9:
        return 0x7533;
    case 10:
        return 0x7534;
    case 0x2001:
        return 0x3004;
    case 0x2002:
        return 0x75f8;
    case 0x2003:
        return 0x75f9;
    case 0x2004:
        return 0x75fa;
    case 0x2005:
        return 0x75fb;
    case 0x3000:
    case 0x4000:
    case 0x4001:
        return 0;
    case 0x3001:
        return 1;
    case 0x3002:
        return 2;
    case 0x3004:
        return 3;
    default:
        return 0xffff;
    }
}

uint16_t
NanStatus_10006378(uint16_t s)
{
    static const uint16_t statuses[] = {0x80, 0x81, 0x82, 0x87, 0x89, 0x8a, 0x8e, 0x8d, 0x8f,
                                        0x90, 0x91, 0x92, 0x93, 0x94, 0x95, 0x96, 0x97, 0x98,
                                        0x99, 0x9a, 0x9b, 0x9c, 0x86, 0x8c, 0x9d, 0x9e};
    if (s >= 0x1000 && s <= 0x1019)
    {
        return statuses[s - 0x1000];
    }
    switch (s)
    {
    case 0x13:
        return 0x15;
    case 0x14:
        return 0x13;
    case 0x15:
        return 0x14;
    default:
        return s;
    }
}

int
NanIsResponse_10006b64(uint16_t id)
{
    switch (id)
    {
    case 0:
    case 2:
    case 4:
    case 6:
    case 10:
    case 12:
    case 18:
    case 21:
    case 23:
    case 25:
    case 28:
    case 31:
        return 1;
    default:
        return 0;
    }
}

int
NanReadTlvChecked(const uint8_t *wire,
                  size_t available,
                  RecoveredNanTlv *tlv,
                  size_t *consumed)
{
    uint16_t len;
    if (!wire || !tlv || !consumed || available < 4)
    {
        return 0;
    }
    len = load16(wire + 2);
    if ((size_t)len > available - 4)
    {
        return 0;
    }
    tlv->type = FirmwareToNanType_10003f1c(load16(wire));
    tlv->length = len;
    tlv->value = len ? wire + 4 : NULL;
    *consumed = (size_t)len + 4;
    return 1;
}

int
NanWriteTlvChecked(const RecoveredNanTlv *tlv,
                   uint8_t *wire,
                   size_t capacity,
                   size_t *written)
{
    size_t i;
    if (!tlv || !wire || !written || capacity < 4 || (size_t)tlv->length > capacity - 4 ||
        (tlv->length && !tlv->value))
    {
        return 0;
    }
    store16(wire, tlv->type);
    store16(wire + 2, tlv->length);
    for (i = 0; i < tlv->length; ++i)
    {
        wire[4 + i] = tlv->value[i];
    }
    *written = (size_t)tlv->length + 4;
    return 1;
}

int
NanWriteTranslatedTlv(uint16_t type,
                      uint16_t length,
                      const uint8_t *value,
                      uint8_t *wire,
                      size_t capacity,
                      size_t *written)
{
    RecoveredNanTlv tlv;
    tlv.type = NanToFirmwareType_10003b04(type);
    tlv.length = length;
    tlv.value = value;
    return NanWriteTlvChecked(&tlv, wire, capacity, written);
}

uint32_t
NanConnectivityFlags_10004488(const uint8_t f[7])
{
    return ((uint32_t)(f[0] != 0) << 16) | ((uint32_t)(f[1] != 0)) | ((uint32_t)(f[2] != 0) << 1) |
           ((uint32_t)(f[3] != 0) << 2) | ((uint32_t)(f[6] != 0) << 3) |
           ((uint32_t)(f[4] != 0) << 4) | ((uint32_t)(f[5] != 0) << 5);
}

void
NanSocialChannels_10004588(const uint8_t input[9],
                           uint32_t output[3])
{
    static const uint8_t channel[3] = {6, 44, 149};
    size_t i;
    if (!output)
    {
        return;
    }
    for (i = 0; i < 3; ++i)
    {
        output[i] =
            ((uint32_t)load16(input + 3 + i * 2) << 16) | ((uint32_t)input[i] << 8) | channel[i];
    }
}

/*++

Routine Description:

    Translate a recognized firmware response into the fixed NAN response layout.

Arguments:

    id and in identify the source; out and their sizes bound the buffers.

Return Value:

    Nonzero on success; zero for unsupported or invalid input.

--*/

int
NanTranslateFixedResponse(uint16_t id,
                          const uint8_t *in,
                          size_t in_size,
                          uint8_t *out,
                          size_t out_size)
{
    uint16_t kind;
    size_t copy_length = 0;
    uint16_t message_length = 0;
    if (!in || !out || in_size < 12 || out_size < 16)
    {
        return 0;
    }
    switch (id)
    {
    case 23:
        kind = 0;
        break;
    case 25:
        kind = 1;
        break;
    case 4:
        kind = 2;
        break;
    case 6:
        kind = 3;
        break;
    case 18:
        kind = 4;
        break;
    case 10:
        kind = 5;
        break;
    case 12:
        kind = 6;
        break;
    case 2:
        kind = 8;
        break;
    case 21:
        kind = 7;
        if (in_size < 14 || out_size < 200)
        {
            return 0;
        }
        message_length = load16(in + 2);
        if (message_length > 14)
        {
            uint16_t value_length;
            if (in_size < 18 || message_length < 18)
            {
                return 0;
            }
            value_length = load16(in + 16);
            if ((size_t)value_length > in_size - 18 ||
                (size_t)value_length > (size_t)message_length - 18)
            {
                return 0;
            }
            copy_length = value_length < 180 ? value_length : 180;
        }
        break;
    case 28:
        kind = 9;
        break;
    case 0:
        kind = 10;
        break;
    case 31:
        kind = 11;
        break;
    default:
        return 0;
    }
    store16(out, (uint16_t)(0x641 + kind * 0x10));
    if (id == 21)
    {
        store16(out + 2, message_length);
    }
    store16(out + 4, load16(in + 4));
    store16(out + 6, load16(in + 6));
    store16(out + 8, id == 21 ? load16(in + 8) : NanStatus_10006378(load16(in + 8)));
    store16(out + 10, (id == 25 || id == 31) ? 0 : load16(in + 10));
    store16(out + 12, kind);
    store16(out + 14, 0);
    if (id == 21)
    {
        size_t i;
        out[16] = in[12];
        out[17] = out[18] = out[19] = 0;
        for (i = 0; i < copy_length; ++i)
        {
            out[20 + i] = in[18 + i];
        }
    }
    return 1;
}
