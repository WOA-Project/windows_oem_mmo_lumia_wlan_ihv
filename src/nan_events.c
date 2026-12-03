#include "nan_wire.h"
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

static size_t
limited(size_t n,
        size_t max)
{
    return n < max ? n : max;
}

size_t
NanEventSize(uint16_t id)
{
    switch (id)
    {
    case 7:
        return 0x583;
    case 8:
    case 14:
    case 15:
    case 26:
        return 12;
    case 13:
        return 0xa8c;
    case 16:
    case 29:
        return 18;
    case 19:
        return 0x415;
    case 32:
        return 0x81d;
    default:
        return 0;
    }
}

static int
discovery(const uint8_t *in,
          size_t size,
          uint8_t *out)
{
    size_t pos = 8, used;
    RecoveredNanTlv t;
    if (size < 9)
    {
        return 0;
    }
    put32(out, in[0]);
    put32(out + 4, in[1]);
    put32(out + 8, in[2] & 3);
    out[16] = (in[2] >> 2) & 15;
    memcpy(out + 12, in + 4, 4);
    while (pos < size)
    {
        if (!NanReadTlvChecked(in + pos, size - pos, &t, &used))
        {
            return -1;
        }
        if (t.type == 0x3004 || t.type == 0x75fb)
        {
            size_t n = limited(t.length, 32);
            size_t len_offset = t.type == 0x3004 ? 0x17 : 0x39;
            put16(out + len_offset, (uint16_t)n);
            if (n)
            {
                memcpy(out + len_offset + 2, t.value, n);
            }
        }
        else if (t.type == 0x75f8)
        {
            size_t n = limited(t.length, 6);
            if (n)
            {
                memcpy(out + 0x11, t.value, n);
            }
        }
        pos += used;
    }
    return 1;
}

static int
service(const uint8_t *in,
        size_t size,
        uint8_t *out)
{
    size_t n;
    if (size < 9)
    {
        return 0;
    }
    out[0] = in[0];
    put32(out + 1, in[1] & 3);
    out[5] = in[2];
    out[6] = in[3];
    out[7] = (in[1] >> 2) & 15;
    memcpy(out + 8, in + 4, 4);
    put32(out + 12, 0);
    if (in[0] >= 2)
    {
        n = limited(size - 8, 1024);
        put32(out + 12, (uint32_t)n);
        memcpy(out + 16, in + 8, n);
    }
    else
    {
        memset(out + 16, 0, 1024);
    }
    return 1;
}

static int
parse_tlvs(uint16_t id,
           const uint8_t *in,
           size_t size,
           uint8_t *out)
{
    size_t pos = 0, used, n;
    RecoveredNanTlv t;
    while (pos < size)
    {
        int result;
        if (!NanReadTlvChecked(in + pos, size - pos, &t, &used))
        {
            return 0;
        }
        n = t.length;
        if (id == 7 || id == 13)
        {
            size_t mac = id == 7 ? 8 : 12;
            size_t attr = id == 7 ? 15 : 0x518;
            size_t attr_data = id == 7 ? 16 : 0x519;
            size_t disc_flag = id == 7 ? 22 : 0x51f;
            size_t disc_data = id == 7 ? 23 : 0x520;
            size_t svc_flag = id == 7 ? 0x72 : 0x57b;
            size_t svc_data = id == 7 ? 0x73 : 0x57c;
            size_t extra_len = id == 7 ? 0x483 : 0x98c;
            size_t extra_data = id == 7 ? 0x484 : 0x98d;
            if (t.type == 0x75f8)
            {
                n = limited(n, 6);
                if (n)
                {
                    memcpy(out + mac, t.value, n);
                }
            }
            else if (t.type == 0x75f9)
            {
                if (n)
                {
                    out[id == 7 ? 14 : 0x517] = t.value[0];
                }
            }
            else if (t.type == 0x75fa)
            {
                n = limited(n, 255);
                out[extra_len] = (uint8_t)n;
                if (n)
                {
                    memcpy(out + extra_data, t.value, n);
                }
            }
            else if (t.type == 0x7532 && n == 4)
            {
                out[attr] = 1;
                memset(out + attr_data, t.value[0] != 0, 6);
            }
            else if (t.type == 0x7533)
            {
                result = discovery(t.value, n, out + disc_data);
                if (result < 0)
                {
                    return 0;
                }
                if (result)
                {
                    out[disc_flag] = 1;
                }
            }
            else if (t.type == 0x75a4)
            {
                if (service(t.value, n, out + svc_data))
                {
                    out[svc_flag] = 1;
                }
            }
            else if (id == 13 && t.type == 4)
            {
                n = limited(n, 1024);
                put16(out + 18, (uint16_t)n);
                if (n)
                {
                    memcpy(out + 20, t.value, n);
                }
            }
            else if (id == 13 && t.type == 1)
            {
                n = limited(n, 255);
                put16(out + 0x414, (uint16_t)n);
                if (n)
                {
                    memcpy(out + 0x416, t.value, n);
                }
            }
        }
        else if (id == 16)
        {
            put32(out + 8, t.type);
            if (t.type <= 2)
            {
                n = limited(n, 6);
                if (n)
                {
                    memcpy(out + 12, t.value, n);
                }
            }
        }
        else if (id == 19)
        {
            if (t.type == 4 || t.type == 6)
            {
                n = limited(n, 1024);
                put16(out + 0x13, (uint16_t)n);
                if (n)
                {
                    memcpy(out + 0x15, t.value, n);
                }
            }
            else if (t.type == 0x75f8)
            {
                n = limited(n, 6);
                if (n)
                {
                    memcpy(out + 12, t.value, n);
                }
            }
        }
        else if (id == 29)
        {
            if (n == 8)
            {
                out[12] = t.value[0] & 1;
                out[13] = (t.value[0] >> 1) & 1;
                memcpy(out + 14, t.value + 4, 4);
            }
        }
        else if (id == 32)
        {
            if (t.type == 0x3005)
            {
                n = limited(n, 6);
                if (n)
                {
                    memcpy(out + 8, t.value, n);
                }
            }
            else if (t.type == 0x7531 && n >= 4)
            {
                out[14] = 1;
                out[15] = (t.value[0] >> 1) & 7;
                memcpy(out + 16, t.value + 1, 3);
                n = limited(n - 4, 1024);
                put32(out + 20, (uint32_t)n);
                if (n)
                {
                    memcpy(out + 24, t.value + 4, n);
                }
            }
            else if (t.type == 0x7534)
            {
                out[0x418] = 1;
                n = limited(n, 1024);
                put32(out + 0x419, (uint32_t)n);
                if (n)
                {
                    memcpy(out + 0x41d, t.value, n);
                }
            }
        }
        pos += used;
    }
    return 1;
}

/*++

Routine Description:

    Translate a recognized firmware event into its fixed NAN event layout. Some selectors update
    the input value in place.

Arguments:

    id and input identify the source; size and reported_size describe it; output, capacity and
    written describe the result.

Return Value:

    Nonzero on success; zero for unsupported or invalid input.

--*/

int
NanTranslateEvent(uint16_t id,
                  uint8_t *input,
                  size_t size,
                  uint32_t reported_size,
                  uint8_t *output,
                  size_t capacity,
                  size_t *written)
{
    size_t length = NanEventSize(id), base;
    uint16_t declared;
    if (!input || !output || !written || !length || capacity < length || size < 8)
    {
        return 0;
    }
    if ((id == 8 || id == 15 || id == 26) && size < 10)
    {
        return 0;
    }
    if (id == 14 && size < 12)
    {
        return 0;
    }
    if ((id == 13 || id == 19) && size < 16)
    {
        return 0;
    }
    declared = get16(input + 2);
    if (id == 7 || id == 13 || id == 16 || id == 19 || id == 29 || id == 32)
    {
        base = id == 13 || id == 19 ? 16 : 8;
        if (declared > size)
        {
            return 0;
        }
    }
    else
    {
        base = 0;
    }
    memset(output, 0, length);
    put16(output, (uint16_t)((id == 7    ? 0
                              : id == 8  ? 1
                              : id == 13 ? 2
                              : id == 14 ? 3
                              : id == 15 ? 4
                              : id == 16 ? 5
                              : id == 19 ? 6
                              : id == 26 ? 7
                              : id == 29 ? 8
                                         : 9) *
                                 16 +
                             1));
    put16(output + 2, id == 14 || id == 15 || id == 26 ? (uint16_t)reported_size : declared);
    memcpy(output + 4, input + 4, 4);
    if (id == 8 || id == 15)
    {
        uint16_t value = (uint16_t)(get16(input + 8) - 0x2000);
        put16(input + 8, value);
        put32(output + 8, value);
    }
    else if (id == 26)
    {
        put32(output + 8, get16(input + 8));
    }
    else if (id == 14)
    {
        memcpy(output + 8, input + 8, 4);
    }
    else
    {
        if (id == 13 || id == 19)
        {
            memcpy(output + 8, input + 8, 4);
            if (id == 13)
            {
                output[0x515] = input[12] & 1;
                output[0x516] = (input[12] >> 1) & 1;
            }
            else
            {
                output[18] = input[12] & 1;
            }
        }
        if (declared > base && !parse_tlvs(id, input + base, declared - base, output))
        {
            return 0;
        }
    }
    *written = length;
    return 1;
}
