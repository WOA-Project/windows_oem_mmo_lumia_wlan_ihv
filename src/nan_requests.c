#include "nan_wire.h"
#include <stdlib.h>
#include <string.h>

static uint16_t
get16(const uint8_t *p)
{
    return (uint16_t)(p[0] | ((uint16_t)p[1] << 8));
}

static uint32_t
get32(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static void
put16(uint8_t *p,
      uint16_t v)
{
    p[0] = (uint8_t)v;
    p[1] = (uint8_t)(v >> 8);
}

static void
put32(uint8_t *p,
      uint32_t v)
{
    p[0] = (uint8_t)v;
    p[1] = (uint8_t)(v >> 8);
    p[2] = (uint8_t)(v >> 16);
    p[3] = (uint8_t)(v >> 24);
}

static void
emit(uint8_t *out,
     size_t *at,
     uint16_t type,
     const uint8_t *value,
     uint16_t n)
{
    put16(out + *at, NanToFirmwareType_10003b04(type));
    put16(out + *at + 2, n);
    memcpy(out + *at + 4, value, n);
    *at += 4 + n;
}

typedef struct Option
{
    uint16_t flag, type, value, length;
} Option;

static int
build_enable(const uint8_t *in,
             size_t size,
             uint8_t *out,
             size_t cap,
             size_t *written)
{
    static const Option mandatory[] = {{0, 0x1000, 8, 1},  {0, 0x100a, 9, 2},  {0, 0x100b, 11, 2},
                                       {0, 0x1001, 13, 1}, {0, 0x1003, 14, 1}, {0, 0x1004, 15, 1},
                                       {0, 0x1005, 18, 1}, {0, 0x1007, 20, 1}};
    static const Option optional[] = {
        {0x16, 0x7594, 0x17, 1}, {0x18, 0x7595, 0x19, 1}, {0x1a, 0x7596, 0x1b, 1},
        {0x10, 0x100c, 0x11, 1}, {0x1c, 0x7597, 0x1d, 1}, {0x1e, 0x7598, 0x1f, 1},
        {0x20, 0x7599, 0x21, 1}, {0x22, 0x759a, 0x23, 1}, {0x24, 0x759b, 0x25, 1},
        {0x26, 0x759c, 0x27, 2}, {0x29, 0x759d, 0x2a, 4}, {0x2e, 0x759e, 0x2f, 6},
        {0x35, 0x759f, 0x35, 1}, {0x40, 0x75a1, 0x41, 8}, {0x49, 0x75a6, 0x4a, 1},
        {0x4b, 0x75a5, 0x4c, 1}};
    size_t i, n = 50, pos = 8;
    uint8_t *scratch;
    uint32_t channels[3];
    if (size < 0x4d)
    {
        return 0;
    }
    for (i = 0; i < sizeof(optional) / sizeof(optional[0]); ++i)
    {
        if (in[optional[i].flag])
        {
            n += 4 + optional[i].length;
        }
    }
    if (in[0x36])
    {
        n += 16;
    }
    if (cap < n)
    {
        return 0;
    }
    scratch = (uint8_t *)calloc(1, n + 8);
    if (!scratch)
    {
        return 0;
    }
    put16(scratch, 0x161);
    put16(scratch + 2, (uint16_t)n);
    memcpy(scratch + 4, in + 4, 4);
    for (i = 0; i < sizeof(mandatory) / sizeof(mandatory[0]); ++i)
    {
        emit(scratch, &pos, mandatory[i].type, in + mandatory[i].value, mandatory[i].length);
    }
    for (i = 0; i < sizeof(optional) / sizeof(optional[0]); ++i)
    {
        if (optional[i].flag == 0x40 && in[0x36])
        {
            size_t j;
            NanSocialChannels_10004588(in + 0x37, channels);
            for (j = 0; j < 3; ++j)
            {
                uint8_t value[4];
                put32(value, channels[j]);
                emit(scratch, &pos, 0x75a0, value, 4);
            }
        }
        if (in[optional[i].flag])
        {
            emit(scratch, &pos, optional[i].type, in + optional[i].value, optional[i].length);
        }
    }
    memcpy(out, scratch, n);
    free(scratch);
    *written = n;
    return 1;
}

static int
build_publish_subscribe(uint16_t selector,
                        const uint8_t *in,
                        size_t size,
                        uint8_t *out,
                        size_t cap,
                        size_t *written)
{
    static const size_t publish_lengths[] = {0x16, 0x11b, 0x51d, 0x61e};
    static const size_t subscribe_lengths[] = {0x16, 0x117, 0x519, 0x61a};
    static const uint16_t types[] = {0, 4, 3, 2};
    static const uint16_t max_length[] = {255, 1024, 255, 255};
    const size_t *offsets = selector == 2 ? publish_lengths : subscribe_lengths;
    size_t i, length = 16, emitted = 16, pos = 16, addresses = 0;
    uint16_t declared[4], copied[4];
    uint32_t flags;
    if (size < (selector == 2 ? 0x722 : 0x71f))
    {
        return 0;
    }
    if (selector == 5)
    {
        addresses = in[0x71e];
        if (addresses > (size - 0x71f) / 6)
        {
            return 0;
        }
        length += addresses * 10;
        emitted += addresses * 10;
    }
    for (i = 0; i < 4; ++i)
    {
        declared[i] = get16(in + offsets[i]);
        copied[i] = declared[i] < max_length[i] ? declared[i] : max_length[i];
        if (copied[i] > size - offsets[i] - 2)
        {
            return 0;
        }
        if (declared[i])
        {
            length += 4 + declared[i];
            emitted += 4 + copied[i];
        }
    }
    length &= 0xffff;
    if (emitted > length || cap < length)
    {
        return 0;
    }
    memset(out, 0, length);
    put16(out, selector == 2 ? 0x31 : 0x91);
    put16(out + 2, (uint16_t)length);
    memcpy(out + 4, in + 4, 8);
    if (selector == 2)
    {
        flags = ((get32(in + 0xd) & 3) << 1) | ((get32(in + 0x11) & 1) << 3) |
                ((uint32_t)(in[0x71f] & 1) << 4) | ((uint32_t)(in[0x720] & 1) << 5) |
                ((get32(in + 0x117) & 3) << 6) | ((uint32_t)in[0x15] << 8) |
                ((uint32_t)in[0x721] << 16);
    }
    else
    {
        flags = (in[0xc] & 1) | ((uint32_t)(in[0xd] & 1) << 1) | ((uint32_t)(in[0xe] & 1) << 2) |
                ((uint32_t)(in[0xf] & 1) << 3) | ((uint32_t)(in[0x10] & 1) << 4) |
                ((get32(in + 0x11) & 3) << 5) | ((uint32_t)in[0x15] << 8) |
                ((uint32_t)(in[0x71b] & 1) << 16) | ((uint32_t)(in[0x71c] & 1) << 17) |
                ((uint32_t)in[0x71d] << 24);
    }
    put32(out + 12, flags);
    for (i = 0; i < 4; ++i)
    {
        if (declared[i])
        {
            emit(out, &pos, types[i], in + offsets[i] + 2, copied[i]);
        }
    }
    for (i = 0; i < addresses; ++i)
    {
        emit(out, &pos, 0x75f8, in + 0x71f + 6 * i, 6);
    }
    *written = length;
    return 1;
}

static int
build_config(const uint8_t *in,
             size_t size,
             uint8_t *out,
             size_t cap,
             size_t *written)
{
    static const Option first[] = {{8, 0x1001, 9, 1}, {0xe, 0x1007, 0xf, 1}};
    static const Option middle[] = {
        {0x23, 0x75a1, 0x24, 8}, {0x2c, 0x75a6, 0x2d, 1}, {0x2e, 0x75a5, 0x2f, 1}};
    static const Option last[] = {{0x13, 0x759b, 0x14, 1},
                                  {0x4a8, 0x100e, 0x4a9, 2},
                                  {0x4a5, 0x100f, 0x4a6, 2},
                                  {10, 0x100c, 11, 1}};
    size_t i, n = 13, pos = 8, nested_len = 0, service_len = 0;
    uint8_t *scratch, *nested = NULL;
    if (size < 0x4ab)
    {
        return 0;
    }
    for (i = 0; i < sizeof(first) / sizeof(first[0]); ++i)
    {
        if (in[first[i].flag])
        {
            n += 4 + first[i].length;
        }
    }
    if (in[0x15])
    {
        n += 6;
    }
    if (in[0x19])
    {
        n += 16;
    }
    for (i = 0; i < sizeof(middle) / sizeof(middle[0]); ++i)
    {
        if (in[middle[i].flag])
        {
            n += 4 + middle[i].length;
        }
    }
    if (in[0x30])
    {
        n += 8;
    }
    if (in[0x38])
    {
        uint32_t kind = get32(in + 0x39);
        size_t data_offset = 0, data_length = 0;
        if (kind == 3)
        {
            data_offset = 0x52;
            data_length = get16(in + 0x50);
        }
        if (kind == 0)
        {
            data_offset = 0x74;
            data_length = get16(in + 0x72);
        }
        if (data_length && data_length > size - data_offset)
        {
            return 0;
        }
        nested_len = 18 + (data_offset ? 4 + data_length : 0);
        if (nested_len > 65535)
        {
            return 0;
        }
        n += 4 + nested_len;
    }
    if (in[0x94])
    {
        service_len = get32(in + 0xa1);
        if (service_len > 65527 || service_len > size - 0xa5)
        {
            return 0;
        }
        n += 12 + service_len;
    }
    for (i = 0; i < sizeof(last) / sizeof(last[0]); ++i)
    {
        if (in[last[i].flag])
        {
            n += 4 + last[i].length;
        }
    }
    n &= 0xffff;
    if (cap < n || n < 13)
    {
        return 0;
    }
    scratch = (uint8_t *)calloc(1, n + 8);
    if (!scratch)
    {
        return 0;
    }
    /* Reject wraparound that would exceed even the original social-channel overrun. */
    {
        size_t required = 13;
        for (i = 0; i < sizeof(first) / sizeof(first[0]); ++i)
        {
            if (in[first[i].flag])
            {
                required += 4 + first[i].length;
            }
        }
        if (in[0x15])
        {
            required += 6;
        }
        if (in[0x19])
        {
            required += 24;
        }
        for (i = 0; i < sizeof(middle) / sizeof(middle[0]); ++i)
        {
            if (in[middle[i].flag])
            {
                required += 4 + middle[i].length;
            }
        }
        if (in[0x30])
        {
            required += 8;
        }
        if (in[0x38])
        {
            required += 4 + nested_len;
        }
        if (in[0x94])
        {
            required += 12 + service_len;
        }
        for (i = 0; i < sizeof(last) / sizeof(last[0]); ++i)
        {
            if (in[last[i].flag])
            {
                required += 4 + last[i].length;
            }
        }
        if (required > n + (in[0x19] ? 8 : 0))
        {
            free(scratch);
            return 0;
        }
    }
    put16(scratch, 0x11);
    put16(scratch + 2, (uint16_t)n);
    memcpy(scratch + 4, in + 4, 4);
    for (i = 0; i < sizeof(first) / sizeof(first[0]); ++i)
    {
        if (in[first[i].flag])
        {
            emit(scratch, &pos, first[i].type, in + first[i].value, first[i].length);
        }
    }
    emit(scratch, &pos, 0x100d, in + 0x12, 1);
    if (in[0x15])
    {
        emit(scratch, &pos, 0x759c, in + 0x16, 2);
    }
    if (in[0x19])
    {
        uint32_t channels[3];
        NanSocialChannels_10004588(in + 0x1a, channels);
        for (i = 0; i < 3; ++i)
        {
            uint8_t value[4];
            put32(value, channels[i]);
            emit(scratch, &pos, 0x75a0, value, 4);
        }
    }
    for (i = 0; i < sizeof(middle) / sizeof(middle[0]); ++i)
    {
        if (in[middle[i].flag])
        {
            emit(scratch, &pos, middle[i].type, in + middle[i].value, middle[i].length);
        }
    }
    if (in[0x30])
    {
        uint8_t value[4];
        uint32_t bits = ((uint32_t)(in[0x31] != 0) << 16) | (in[0x32] != 0) |
                        ((uint32_t)(in[0x33] != 0) << 1) | ((uint32_t)(in[0x34] != 0) << 2) |
                        ((uint32_t)(in[0x37] != 0) << 3) | ((uint32_t)(in[0x35] != 0) << 4) |
                        ((uint32_t)(in[0x36] != 0) << 5);
        put32(value, bits);
        emit(scratch, &pos, 0x75a2, value, 4);
    }
    if (in[0x38])
    {
        uint32_t kind = get32(in + 0x39);
        size_t p = 8;
        nested = (uint8_t *)calloc(1, nested_len);
        if (!nested)
        {
            free(scratch);
            return 0;
        }
        nested[0] = in[0x39];
        nested[1] = in[0x3d];
        nested[2] = (uint8_t)((in[0x41] != 0) | ((get32(in + 0x42) & 3) << 1));
        memcpy(nested + 4, in + 0x46, 4);
        emit(nested, &p, 0x75f8, in + 0x4a, 6);
        if (kind == 3)
        {
            emit(nested, &p, 0x3004, in + 0x52, get16(in + 0x50));
        }
        if (kind == 0)
        {
            emit(nested, &p, 0x2005, in + 0x74, get16(in + 0x72));
        }
        emit(scratch, &pos, 0x75a3, nested, (uint16_t)nested_len);
        free(nested);
    }
    if (in[0x94])
    {
        uint8_t *value = scratch + pos + 4;
        value[0] = in[0x95];
        value[1] = (uint8_t)(((in[0x9c] & 15) << 2) | (get32(in + 0x96) & 3));
        value[2] = in[0x9a];
        value[3] = in[0x9b];
        memcpy(value + 4, in + 0x9d, 4);
        memcpy(value + 8, in + 0xa5, service_len);
        put16(scratch + pos, NanToFirmwareType_10003b04(0x75a4));
        put16(scratch + pos + 2, (uint16_t)(8 + service_len));
        pos += 12 + service_len;
    }
    for (i = 0; i < sizeof(last) / sizeof(last[0]); ++i)
    {
        if (in[last[i].flag])
        {
            emit(scratch, &pos, last[i].type, in + last[i].value, last[i].length);
        }
    }
    memcpy(out, scratch, n);
    free(scratch);
    *written = n;
    return 1;
}

/*++

Routine Description:

    Translate the supported complex NAN requests into firmware wire bytes.

Arguments:

    selector and input identify the request; output, capacity and written bound the result.

Return Value:

    Nonzero on success; zero for unsupported or invalid input.

--*/

int
NanBuildComplexRequest(uint16_t selector,
                       const uint8_t *input,
                       size_t size,
                       uint8_t *output,
                       size_t capacity,
                       size_t *written)
{
    if (!input || !output || !written)
    {
        return 0;
    }
    if (selector == 0)
    {
        return build_enable(input, size, output, capacity, written);
    }
    if (selector == 2 || selector == 5)
    {
        return build_publish_subscribe(selector, input, size, output, capacity, written);
    }
    if (selector == 8)
    {
        return build_config(input, size, output, capacity, written);
    }
    return 0;
}
