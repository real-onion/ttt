#include "ref10.h"

struct v2i
{
    i32 x;
    i32 y;
};

static i32 Egcd(i32 a, u32 b, i32 *inv)
{
    ASSERT(inv);
    i32 old_r = a;
    i32 r = b;
    i32 old_s = 1;
    i32 s = 0;
    while (r != 0)
    {
        i32 q = old_r / r;
        i32 tmp = old_r - q*r;
        old_r = r;
        r = tmp;
        tmp = old_s - q*s;
        old_s = s;
        s = tmp;
    }
    if (old_s < 0)
    {
        old_s += b;
    }
    *inv = old_s;
    
    return old_r;
}

// NOTE: this function assumes field_length is prime
static i32 FiniteFieldDivide0(i32 a, i32 b, u32 field_length)
{
    i32 inv_b;
    if (Egcd(b, field_length, &inv_b) != 1)
    {
        ASSERT(0); // TODO: remove this and simply return 0?
        return 0;
    }
    i32 result = a * inv_b;
    result %= field_length;
    return result;
}

static i32 ModPow(i32 base, i32 exp, u32 field_length)
{
    i32 result = 1;
    base %= field_length;
    while (exp > 0)
    {
        if (exp & 1)
        {
            result = (result * base) % field_length;
        }
        base = (base * base) % field_length;
        exp >>= 1;
    }
    return result;
}

static i32 Legendre(i32 a, i32 p)
{
    i32 ls = ModPow(a, (p - 1) / 2, p);
    i32 result = (ls == p-1) ? -1 : ls;
    return result;
}

// NOTE: this function assumes field_length is prime
// NOTE: if square root for a specified number is undefined, function returns 0
static i32 FiniteFieldSquareRoot0(i32 number, u32 field_length)
{
    i32 result = 0;

    number %= field_length;

    if (number > 0)
    {
        if (Legendre(number, field_length) == 1)
        {
            i32 Q = field_length - 1;
            i32 S = 0;
            while ((Q & 1) == 0)
            {
                Q >>= 1;
                S++;
            }
            if (S == 1)
            {
                // p = 3 (mod 4) -> direct formula
                result = ModPow(number, (field_length + 1) / 4, field_length);
            }
            else
            {
                i32 z = 2;
                while (Legendre(z, field_length) != -1)
                {
                    z++;
                }

                i32 c = ModPow(z, Q, field_length);
                result = ModPow(number, (Q + 1) / 2, field_length);
                i32 t = ModPow(number, Q, field_length);
                i32 M = S;

                while (t != 1)
                {
                    i32 i = 1;
                    i32 t2i = (t*t) % field_length;
                    while (t2i != 1)
                    {
                        t2i = (t2i * t2i) % field_length;
                        i++;
                    }

                    i32 b = c;
                    for (i32 j = 0; j < M - i - 1; j++)
                    {
                        b = (b * b) % field_length;
                    }

                    result = (result * b) % field_length;
                    c = (b * b) % field_length;
                    t = (t * c) % field_length;
                    M = i;
                }
            }
        }
        else
        {
            // no root
            ASSERT(0); // TODO: should we assert here?
        }
    }
    
    return result;
}

static i32 Normalize(i32 a, u32 field_length)
{
    i32 result = a;
    while (result < 0)
    {
        result += field_length;
    }
    result %= field_length;
    return result;
}

static v2i AddPoints(v2i P1, v2i P2, u32 field_length)
{
    v2i result;
    u32 lambda = FiniteFieldDivide0(P2.y - P1.y, P2.x - P1.x, field_length);
    result.x = lambda*lambda - P1.x - P2.x;
    result.x = Normalize(result.x, field_length);
    result.y = lambda*(P1.x-result.x) - P1.y;
    result.y = Normalize(result.y, field_length);
    return result;
}

static v2i DoublePoint(v2i P, u32 field_length)
{
    v2i result;
    u32 lambda = FiniteFieldDivide0(3*P.x*P.x+9, 2*P.y, field_length);
    result.x = lambda*lambda - 2*P.x;
    result.x = Normalize(result.x, field_length);
    result.y = lambda*(P.x-result.x) - P.y;
    result.y = Normalize(result.y, field_length);
    return result;
}

u32 f(u32 x, u32 field_length)
{
    u32 t1 = x*x*x+9*x+1;
    u32 t2 = t1 % field_length;
    u32 y = t2;
    return y;
}

static u32 rightrotate(u32 number, u32 rotate)
{
    u32 result = (number >> rotate) | (number << (32-rotate));
    return result;
}

static u32 leftrotate(u32 number, u32 rotate)
{
    u32 result = (number << rotate) | (number >> (32-rotate));
    return result;
}

static void LoadU32IntoMemoryBigEndian(u8 *memory, u32 number)
{
    memory[0] = number >> 24;
    memory[1] = number >> 16;
    memory[2] = number >> 8 ;
    memory[3] = number >> 0 ;
}

static void LoadU32IntoMemory(u8 *memory, u32 number)
{
    memory[3] = number >> 24;
    memory[2] = number >> 16;
    memory[1] = number >> 8 ;
    memory[0] = number >> 0 ;
}

static void LoadU64IntoMemoryBigEndian(u8 *memory, u64 number)
{
    memory[0] = number >> 56;
    memory[1] = number >> 48;
    memory[2] = number >> 40;
    memory[3] = number >> 32;
    memory[4] = number >> 24;
    memory[5] = number >> 16;
    memory[6] = number >> 8 ;
    memory[7] = number >> 0 ;
}

// NOTE: implementation of wikipedia pseudocode
// https://en.wikipedia.org/wiki/SHA-2
static string_view Sha256(MemoryArena *arena, string_view message)
{
    u32 h0 = 0x6A09E667;
    u32 h1 = 0xBB67AE85;
    u32 h2 = 0x3C6EF372;
    u32 h3 = 0xA54FF53A;
    u32 h4 = 0x510E527F;
    u32 h5 = 0x9B05688C;
    u32 h6 = 0x1F83D9AB;
    u32 h7 = 0x5BE0CD19;

    u32 k[64] =
    {
        0x428A2F98, 0x71374491, 0xB5C0FBCF, 0xE9B5DBA5, 0x3956C25B, 0x59F111F1, 0x923F82A4, 0xAB1C5ED5,
        0xD807AA98, 0x12835B01, 0x243185BE, 0x550C7DC3, 0x72BE5D74, 0x80DEB1FE, 0x9BDC06A7, 0xC19BF174,
        0xE49B69C1, 0xEFBE4786, 0x0FC19DC6, 0x240CA1CC, 0x2DE92C6F, 0x4A7484AA, 0x5CB0A9DC, 0x76F988DA,
        0x983E5152, 0xA831C66D, 0xB00327C8, 0xBF597FC7, 0xC6E00BF3, 0xD5A79147, 0x06CA6351, 0x14292967,
        0x27B70A85, 0x2E1B2138, 0x4D2C6DFC, 0x53380D13, 0x650A7354, 0x766A0ABB, 0x81C2C92E, 0x92722C85,
        0xA2BFE8A1, 0xA81A664B, 0xC24B8B70, 0xC76C51A3, 0xD192E819, 0xD6990624, 0xF40E3585, 0x106AA070,
        0x19A4C116, 0x1E376C08, 0x2748774C, 0x34B0BCB5, 0x391C0CB3, 0x4ED8AA4A, 0x5B9CCA4F, 0x682E6FF3,
        0x748F82EE, 0x78A5636F, 0x84C87814, 0x8CC70208, 0x90BEFFFA, 0xA4506CEB, 0xBEF9A3F7, 0xC67178F2
    };

    u32 pad_byte_count = (message.count + 8) % 64;
    pad_byte_count = 64 - pad_byte_count;
    u64 message_bit_count = (u64)message.count * 8;

    array_view padded_message;
    padded_message.count = message.count + pad_byte_count + 8;
    padded_message.data = ArenaPushArray(arena, padded_message.count, u8);
    for (u32 i = 0; i < message.count; i++)
    {
        padded_message.data[i] = message.data[i];
    }
    u8 pad_byte = 0b1000'0000;
    for (u32 i = 0; i < pad_byte_count; i++)
    {
        padded_message.data[message.count + i] = pad_byte;
        pad_byte = 0;
    }
    LoadU64IntoMemoryBigEndian(padded_message.data + message.count + pad_byte_count, message_bit_count);

    ASSERT(padded_message.count % 64 == 0);
    u32 chunk_count = padded_message.count / 64;

    for (u32 chunk_number = 0; chunk_number < chunk_count; chunk_number++)
    {
        u8 *chunk = (u8*)padded_message.data + 64*chunk_number;
        u32 words[64];
        for (u32 i = 0; i < 16; i++)
        {
            words[i] =  (((u32)(chunk[0+4*i])) << 24) |
                        (((u32)(chunk[1+4*i])) << 16) |
                        (((u32)(chunk[2+4*i])) << 8 ) |
                        (((u32)(chunk[3+4*i])) << 0 );
        }
        for (u32 i = 16; i < 64; i++)
        {
            u32 s0 = rightrotate(words[i-15], 7) ^ rightrotate(words[i-15], 18) ^ (words[i-15] >> 3);
            u32 s1 = rightrotate(words[i-2], 17) ^ rightrotate(words[i-2], 19) ^ (words[i-2] >> 10);
            words[i] = words[i-16] + s0 + words[i-7] + s1;
        }

        u32 a = h0;
        u32 b = h1;
        u32 c = h2;
        u32 d = h3;
        u32 e = h4;
        u32 f = h5;
        u32 g = h6;
        u32 h = h7;

        for (u32 i = 0; i < 64; i++)
        {
            u32 S1 = rightrotate(e, 6) ^ rightrotate(e, 11) ^ rightrotate(e, 25);
            u32 ch = (e & f) ^ ((~e) & g);
            u32 temp1 = h + S1 + ch + k[i] + words[i];
            u32 S0 = rightrotate(a, 2) ^ rightrotate(a, 13) ^ rightrotate(a, 22);
            u32 maj = (a & b) ^ (a & c) ^ (b & c);
            u32 temp2 = S0 + maj;

            h = g;
            g = f;
            f = e;
            e = d + temp1;
            d = c;
            c = b;
            b = a;
            a = temp1 + temp2;
        }

        h0 += a;
        h1 += b;
        h2 += c;
        h3 += d;
        h4 += e;
        h5 += f;
        h6 += g;
        h7 += h;
    }

    string_view result;
    result.count = 32;
    result.data = ArenaPushArray(arena, 32, u8);
    LoadU32IntoMemoryBigEndian(result.data,      h0);
    LoadU32IntoMemoryBigEndian(result.data + 4,  h1);
    LoadU32IntoMemoryBigEndian(result.data + 8,  h2);
    LoadU32IntoMemoryBigEndian(result.data + 12, h3);
    LoadU32IntoMemoryBigEndian(result.data + 16, h4);
    LoadU32IntoMemoryBigEndian(result.data + 20, h5);
    LoadU32IntoMemoryBigEndian(result.data + 24, h6);
    LoadU32IntoMemoryBigEndian(result.data + 28, h7);

    return result;
}

// NOTE: Implementation of SHA-1 pseudocode from wikipedia
// https://en.wikipedia.org/wiki/SHA-1
static string_view Sha1(MemoryArena *arena, string_view message)
{
    string_view result = {};

    u32 h0 = 0x67452301;
    u32 h1 = 0xEFCDAB89;
    u32 h2 = 0x98BADCFE;
    u32 h3 = 0x10325476;
    u32 h4 = 0xC3D2E1F0;

    u32 pad_byte_count = (message.count + 8) % 64;
    pad_byte_count = 64 - pad_byte_count;
    u64 message_bit_count = (u64)message.count * 8;

    array_view padded_message;
    padded_message.count = message.count + pad_byte_count + 8;
    padded_message.data = ArenaPushArray(arena, padded_message.count, u8);
    for (u32 i = 0; i < message.count; i++)
    {
        padded_message.data[i] = message.data[i];
    }
    u8 pad_byte = 0b1000'0000;
    for (u32 i = 0; i < pad_byte_count; i++)
    {
        padded_message.data[message.count + i] = pad_byte;
        pad_byte = 0;
    }
    LoadU64IntoMemoryBigEndian(padded_message.data + message.count + pad_byte_count, message_bit_count);

    ASSERT(padded_message.count % 64 == 0);
    u32 chunk_count = padded_message.count / 64;

    for (u32 chunk_number = 0; chunk_number < chunk_count; chunk_number++)
    {
        u8 *chunk = (u8*)padded_message.data + 64*chunk_number;
        u32 words[80];
        for (u32 i = 0; i < 16; i++)
        {
            words[i] =  (((u32)(chunk[0+4*i])) << 24) |
                        (((u32)(chunk[1+4*i])) << 16) |
                        (((u32)(chunk[2+4*i])) << 8 ) |
                        (((u32)(chunk[3+4*i])) << 0 );
        }
        for (u32 i = 16; i < 80; i++)
        {
            words[i] = leftrotate(words[i-3] ^ words[i-8] ^ words[i-14] ^ words[i-16], 1);
        }

        u32 a = h0;
        u32 b = h1;
        u32 c = h2;
        u32 d = h3;
        u32 e = h4;

        for (u32 i = 0; i < 80; i++)
        {
            u32 f = 0;
            u32 k = 0;
            if (i <= 19)
            {
                f = (b & c) | ((~b) & d);
                k = 0x5A827999;
            }
            else if (i <= 39)
            {
                f = b ^ c ^ d;
                k = 0x6ED9EBA1;
            }
            else if (i <= 59)
            {
                f = (b & c) | (b & d) | (c & d);
                k = 0x8F1BBCDC;
            }
            else
            {
                f = b ^ c ^ d;
                k = 0xCA62C1D6;
            }

            u32 temp = leftrotate(a, 5) + f + e + k + words[i];
            e = d;
            d = c;
            c = leftrotate(b, 30);
            b = a;
            a = temp;
        }

        h0 += a;
        h1 += b;
        h2 += c;
        h3 += d;
        h4 += e;
    }

    result.data = ArenaPushArray(arena, 20, u8);
    result.count = 20;
    LoadU32IntoMemoryBigEndian(result.data,      h0);
    LoadU32IntoMemoryBigEndian(result.data + 4,  h1);
    LoadU32IntoMemoryBigEndian(result.data + 8,  h2);
    LoadU32IntoMemoryBigEndian(result.data + 12, h3);
    LoadU32IntoMemoryBigEndian(result.data + 16, h4);
    
    return result;
}

static string_view HmacSha256(MemoryArena *arena, string_view key, string_view message)
{
    string_view result = {};
    u32 block_size = 64;
    if (key.count > block_size)
    {
        key = Sha256(arena, key);
    }

    if (key.count < block_size)
    {
        string_view padded_key;
        padded_key.count = block_size;
        padded_key.data = ArenaPushArray(arena, block_size, u8);
        for (u32 i = 0; i < block_size; i++)
        {
            padded_key.data[i] = 0;
            if (i < key.count)
            {
                padded_key.data[i] = key.data[i];
            }
        }
        key = padded_key;
    }

    u8 o_key_pad[64];
    u8 i_key_pad[64];
    for (u32 i = 0; i < 64; i++)
    {
        o_key_pad[i] = key.data[i] ^ 0x5c;
        i_key_pad[i] = key.data[i] ^ 0x36;
    }

    string_view i_key_pad_message = Concat(arena, StringView(64, (u8*)i_key_pad), message);
    string_view hash1 = Sha256(arena, i_key_pad_message);
    string_view o_key_pad_hash1 = Concat(arena, StringView(64, (u8*)o_key_pad), hash1);
    result = Sha256(arena, o_key_pad_hash1);
    
    return result;
}
static string_view HmacSha1(MemoryArena *arena, string_view key, string_view message)
{
    string_view result = {};
    u32 block_size = 64;
    if (key.count > block_size)
    {
        key = Sha1(arena, key);
    }

    if (key.count < block_size)
    {
        string_view padded_key;
        padded_key.count = block_size;
        padded_key.data = ArenaPushArray(arena, block_size, u8);
        for (u32 i = 0; i < block_size; i++)
        {
            padded_key.data[i] = 0;
            if (i < key.count)
            {
                padded_key.data[i] = key.data[i];
            }
        }
        key = padded_key;
    }

    u8 o_key_pad[64];
    u8 i_key_pad[64];
    for (u32 i = 0; i < 64; i++)
    {
        o_key_pad[i] = key.data[i] ^ 0x5c;
        i_key_pad[i] = key.data[i] ^ 0x36;
    }

    string_view i_key_pad_message = Concat(arena, StringView(64, (u8*)i_key_pad), message);
    string_view hash1 = Sha1(arena, i_key_pad_message);
    string_view o_key_pad_hash1 = Concat(arena, StringView(64, (u8*)o_key_pad), hash1);
    result = Sha1(arena, o_key_pad_hash1);
    
    return result;
}

 u8 Sbox[] = {
0x63, 0x7c, 0x77, 0x7b, 0xf2, 0x6b, 0x6f, 0xc5, 0x30, 0x01, 0x67, 0x2b, 0xfe, 0xd7, 0xab, 0x76, 
0xca, 0x82, 0xc9, 0x7d, 0xfa, 0x59, 0x47, 0xf0, 0xad, 0xd4, 0xa2, 0xaf, 0x9c, 0xa4, 0x72, 0xc0, 
0xb7, 0xfd, 0x93, 0x26, 0x36, 0x3f, 0xf7, 0xcc, 0x34, 0xa5, 0xe5, 0xf1, 0x71, 0xd8, 0x31, 0x15, 
0x04, 0xc7, 0x23, 0xc3, 0x18, 0x96, 0x05, 0x9a, 0x07, 0x12, 0x80, 0xe2, 0xeb, 0x27, 0xb2, 0x75, 
0x09, 0x83, 0x2c, 0x1a, 0x1b, 0x6e, 0x5a, 0xa0, 0x52, 0x3b, 0xd6, 0xb3, 0x29, 0xe3, 0x2f, 0x84, 
0x53, 0xd1, 0x00, 0xed, 0x20, 0xfc, 0xb1, 0x5b, 0x6a, 0xcb, 0xbe, 0x39, 0x4a, 0x4c, 0x58, 0xcf, 
0xd0, 0xef, 0xaa, 0xfb, 0x43, 0x4d, 0x33, 0x85, 0x45, 0xf9, 0x02, 0x7f, 0x50, 0x3c, 0x9f, 0xa8, 
0x51, 0xa3, 0x40, 0x8f, 0x92, 0x9d, 0x38, 0xf5, 0xbc, 0xb6, 0xda, 0x21, 0x10, 0xff, 0xf3, 0xd2, 
0xcd, 0x0c, 0x13, 0xec, 0x5f, 0x97, 0x44, 0x17, 0xc4, 0xa7, 0x7e, 0x3d, 0x64, 0x5d, 0x19, 0x73, 
0x60, 0x81, 0x4f, 0xdc, 0x22, 0x2a, 0x90, 0x88, 0x46, 0xee, 0xb8, 0x14, 0xde, 0x5e, 0x0b, 0xdb, 
0xe0, 0x32, 0x3a, 0x0a, 0x49, 0x06, 0x24, 0x5c, 0xc2, 0xd3, 0xac, 0x62, 0x91, 0x95, 0xe4, 0x79, 
0xe7, 0xc8, 0x37, 0x6d, 0x8d, 0xd5, 0x4e, 0xa9, 0x6c, 0x56, 0xf4, 0xea, 0x65, 0x7a, 0xae, 0x08, 
0xba, 0x78, 0x25, 0x2e, 0x1c, 0xa6, 0xb4, 0xc6, 0xe8, 0xdd, 0x74, 0x1f, 0x4b, 0xbd, 0x8b, 0x8a, 
0x70, 0x3e, 0xb5, 0x66, 0x48, 0x03, 0xf6, 0x0e, 0x61, 0x35, 0x57, 0xb9, 0x86, 0xc1, 0x1d, 0x9e, 
0xe1, 0xf8, 0x98, 0x11, 0x69, 0xd9, 0x8e, 0x94, 0x9b, 0x1e, 0x87, 0xe9, 0xce, 0x55, 0x28, 0xdf, 
0x8c, 0xa1, 0x89, 0x0d, 0xbf, 0xe6, 0x42, 0x68, 0x41, 0x99, 0x2d, 0x0f, 0xb0, 0x54, 0xbb, 0x16
};

u8 Rcon[] = {
    0x00, 0x00, 0x00, 0x00,
    0x01, 0x00, 0x00, 0x00,
    0x02, 0x00, 0x00, 0x00,
    0x04, 0x00, 0x00, 0x00,
    0x08, 0x00, 0x00, 0x00,
    0x10, 0x00, 0x00, 0x00,
    0x20, 0x00, 0x00, 0x00,
    0x40, 0x00, 0x00, 0x00,
    0x80, 0x00, 0x00, 0x00,
    0x1b, 0x00, 0x00, 0x00,
    0x36, 0x00, 0x00, 0x00
};

static string_view KeyExpansion(MemoryArena *arena, string_view key)
{
    u32 temp;
    u32 i = 0;
    u32 expanded_key_byte_count = 11*4*4;
    array_view result;
    result.count = expanded_key_byte_count;
    result.data = ArenaPushArray(arena, result.count, u8);

    while (i < 16)
    {
        result.data[i] =  key.data[i];
        i++;
    }

    i = 4;

    while (i < 4*11)
    {
        u8 temp[4];
        temp[0] = result.data[(i-1)*4+0];
        temp[1] = result.data[(i-1)*4+1];
        temp[2] = result.data[(i-1)*4+2];
        temp[3] = result.data[(i-1)*4+3];
        if (i % 4 == 0)
        {
            // rotate
            u8 temp_temp = temp[3];
            temp[3] = temp[0];
            temp[0] = temp[1];
            temp[1] = temp[2];
            temp[2] = temp_temp;
            // sub
            temp[0] = Sbox[temp[0]];
            temp[1] = Sbox[temp[1]];
            temp[2] = Sbox[temp[2]];
            temp[3] = Sbox[temp[3]];
            // rcon
            temp[0] ^= Rcon[i];
        }
        //else if ((4 > 6) and (i % mod 4 == 4)) {...}
        result.data[i*4+0] = result.data[(i-4)*4+0] ^ temp[0];
        result.data[i*4+1] = result.data[(i-4)*4+1] ^ temp[1];
        result.data[i*4+2] = result.data[(i-4)*4+2] ^ temp[2];
        result.data[i*4+3] = result.data[(i-4)*4+3] ^ temp[3];
        i++;
    }

    return (string_view)result;
}

u8 InvSbox[] = {
0x52, 0x09, 0x6a, 0xd5, 0x30, 0x36, 0xa5, 0x38, 0xbf, 0x40, 0xa3, 0x9e, 0x81, 0xf3, 0xd7, 0xfb,
0x7c, 0xe3, 0x39, 0x82, 0x9b, 0x2f, 0xff, 0x87, 0x34, 0x8e, 0x43, 0x44, 0xc4, 0xde, 0xe9, 0xcb,
0x54, 0x7b, 0x94, 0x32, 0xa6, 0xc2, 0x23, 0x3d, 0xee, 0x4c, 0x95, 0x0b, 0x42, 0xfa, 0xc3, 0x4e,
0x08, 0x2e, 0xa1, 0x66, 0x28, 0xd9, 0x24, 0xb2, 0x76, 0x5b, 0xa2, 0x49, 0x6d, 0x8b, 0xd1, 0x25,
0x72, 0xf8, 0xf6, 0x64, 0x86, 0x68, 0x98, 0x16, 0xd4, 0xa4, 0x5c, 0xcc, 0x5d, 0x65, 0xb6, 0x92,
0x6c, 0x70, 0x48, 0x50, 0xfd, 0xed, 0xb9, 0xda, 0x5e, 0x15, 0x46, 0x57, 0xa7, 0x8d, 0x9d, 0x84,
0x90, 0xd8, 0xab, 0x00, 0x8c, 0xbc, 0xd3, 0x0a, 0xf7, 0xe4, 0x58, 0x05, 0xb8, 0xb3, 0x45, 0x06,
0xd0, 0x2c, 0x1e, 0x8f, 0xca, 0x3f, 0x0f, 0x02, 0xc1, 0xaf, 0xbd, 0x03, 0x01, 0x13, 0x8a, 0x6b,
0x3a, 0x91, 0x11, 0x41, 0x4f, 0x67, 0xdc, 0xea, 0x97, 0xf2, 0xcf, 0xce, 0xf0, 0xb4, 0xe6, 0x73,
0x96, 0xac, 0x74, 0x22, 0xe7, 0xad, 0x35, 0x85, 0xe2, 0xf9, 0x37, 0xe8, 0x1c, 0x75, 0xdf, 0x6e,
0x47, 0xf1, 0x1a, 0x71, 0x1d, 0x29, 0xc5, 0x89, 0x6f, 0xb7, 0x62, 0x0e, 0xaa, 0x18, 0xbe, 0x1b,
0xfc, 0x56, 0x3e, 0x4b, 0xc6, 0xd2, 0x79, 0x20, 0x9a, 0xdb, 0xc0, 0xfe, 0x78, 0xcd, 0x5a, 0xf4,
0x1f, 0xdd, 0xa8, 0x33, 0x88, 0x07, 0xc7, 0x31, 0xb1, 0x12, 0x10, 0x59, 0x27, 0x80, 0xec, 0x5f,
0x60, 0x51, 0x7f, 0xa9, 0x19, 0xb5, 0x4a, 0x0d, 0x2d, 0xe5, 0x7a, 0x9f, 0x93, 0xc9, 0x9c, 0xef,
0xa0, 0xe0, 0x3b, 0x4d, 0xae, 0x2a, 0xf5, 0xb0, 0xc8, 0xeb, 0xbb, 0x3c, 0x83, 0x53, 0x99, 0x61,
0x17, 0x2b, 0x04, 0x7e, 0xba, 0x77, 0xd6, 0x26, 0xe1, 0x69, 0x14, 0x63, 0x55, 0x21, 0x0c, 0x7d
};

static void SubBytes(array_view state)
{
    for (u32 i = 0; i < 16; i++)
    {
        state.data[i] = Sbox[state.data[i]];
    }
}
static void InvSubBytes(array_view state)
{
    for (u32 i = 0; i < 16; i++)
    {
        state.data[i] = InvSbox[state.data[i]];
    }
}

// NOTE: converts 4x4 _column-major_ matrix coordinates to a 1-D array index
static u32 SafeColRowToIndex(i32 col, i32 row)
{
    while (col < 0)
    {
        col += 4;
    }
    while (col >= 4)
    {
        col -= 4;
    }
    while (row < 0)
    {
        row += 4;
    }
    while (row >= 4)
    {
        row -= 4;
    }
    u32 result = 4*col + row;
    return result;
}
inline u32 SafeRowColToIndex(i32 row, i32 col)
{
    u32 result = SafeColRowToIndex(col, row);
    return result;
}

static void ShiftRows(array_view state)
{
    u8 *data = (u8*)state.data;
    for (u32 row = 1; row < 4; row++)
    {
        for (u32 shift = 0; shift < row; shift++)
        {
            u8 temp = data[SafeColRowToIndex(0, row)];
            data[SafeColRowToIndex(0, row)] = data[SafeColRowToIndex(1, row)];
            data[SafeColRowToIndex(1, row)] = data[SafeColRowToIndex(2, row)];
            data[SafeColRowToIndex(2, row)] = data[SafeColRowToIndex(3, row)];
            data[SafeColRowToIndex(3, row)] = temp;
        }
    }
}

static void InvShiftRows(array_view state)
{
    u8 *data = (u8*)state.data;
    for (u32 row = 1; row < 4; row++)
    {
        for (u32 shift = 0; shift < row; shift++)
        {
            u8 temp = data[SafeColRowToIndex(0, row)];
            data[SafeColRowToIndex(0, row)] = data[SafeColRowToIndex(3, row)];
            data[SafeColRowToIndex(3, row)] = data[SafeColRowToIndex(2, row)];
            data[SafeColRowToIndex(2, row)] = data[SafeColRowToIndex(1, row)];
            data[SafeColRowToIndex(1, row)] = temp;
        }
    }
}

// Galois Field (256) multiplication, taken from wikipedia:
// https://en.wikipedia.org/wiki/Rijndael_MixColumns
static u8 Gmul(u8 a, u8 b)
{
    u8 p = 0;

    for (u32 counter = 0; counter < 8; counter++)
    {
        if ((b & 1) != 0)
        {
            p ^= a;
        }

        b32 hi_bit_set = (a & 0x80) != 0;
        a <<= 1;
        if (hi_bit_set)
        {
            a ^= 0x1B;
        }
        b >>= 1;
    }

    return p;
}

static void MixColumns(array_view state)
{
    u8 *data = (u8*)state.data;
    u8 result[16];
    for (u32 col = 0; col < 4; col++)
    {
        result[SafeRowColToIndex(0, col)] = (u8)(Gmul(2, data[SafeRowColToIndex(0, col)]) ^
                                                 Gmul(3, data[SafeRowColToIndex(1, col)]) ^
                                                         data[SafeRowColToIndex(2, col)]  ^
                                                         data[SafeRowColToIndex(3, col)] );
        result[SafeRowColToIndex(1, col)] = (u8)(        data[SafeRowColToIndex(0, col)]  ^
                                                 Gmul(2, data[SafeRowColToIndex(1, col)]) ^
                                                 Gmul(3, data[SafeRowColToIndex(2, col)]) ^
                                                         data[SafeRowColToIndex(3, col)] );
        result[SafeRowColToIndex(2, col)] = (u8)(        data[SafeRowColToIndex(0, col)]  ^
                                                         data[SafeRowColToIndex(1, col)]  ^
                                                 Gmul(2, data[SafeRowColToIndex(2, col)]) ^
                                                 Gmul(3, data[SafeRowColToIndex(3, col)]));
        result[SafeRowColToIndex(3, col)] = (u8)(Gmul(3, data[SafeRowColToIndex(0, col)]) ^
                                                         data[SafeRowColToIndex(1, col)]  ^
                                                         data[SafeRowColToIndex(2, col)]  ^
                                                 Gmul(2, data[SafeRowColToIndex(3, col)]));
    }
    
    for (u32 i = 0; i < 16; i++)
    {
        data[i] = result[i];
    }
}
static void InvMixColumns(array_view state)
{
    u8 *data = (u8*)state.data;
    u8 result[16];
    for (u32 col = 0; col < 4; col++)
    {
        result[SafeRowColToIndex(0, col)] = (u8)(Gmul(14, data[SafeRowColToIndex(0, col)]) ^
                                                 Gmul(11, data[SafeRowColToIndex(1, col)]) ^
                                                 Gmul(13, data[SafeRowColToIndex(2, col)]) ^
                                                 Gmul(9 , data[SafeRowColToIndex(3, col)]) );
        result[SafeRowColToIndex(1, col)] = (u8)(Gmul(9 , data[SafeRowColToIndex(0, col)])  ^
                                                 Gmul(14, data[SafeRowColToIndex(1, col)]) ^
                                                 Gmul(11, data[SafeRowColToIndex(2, col)]) ^
                                                 Gmul(13, data[SafeRowColToIndex(3, col)]) );
        result[SafeRowColToIndex(2, col)] = (u8)(Gmul(13, data[SafeRowColToIndex(0, col)])  ^
                                                 Gmul(9 , data[SafeRowColToIndex(1, col)])  ^
                                                 Gmul(14, data[SafeRowColToIndex(2, col)]) ^
                                                 Gmul(11, data[SafeRowColToIndex(3, col)]));
        result[SafeRowColToIndex(3, col)] = (u8)(Gmul(11, data[SafeRowColToIndex(0, col)]) ^
                                                 Gmul(13, data[SafeRowColToIndex(1, col)])  ^
                                                 Gmul(9 , data[SafeRowColToIndex(2, col)])  ^
                                                 Gmul(14, data[SafeRowColToIndex(3, col)]));
    }
    
    for (u32 i = 0; i < 16; i++)
    {
        data[i] = result[i];
    }
}

static void AddRoundKey(array_view state, string_view round_key)
{
    for (i32 i = 0; i < 16; i++)
    {
        state.data[i] ^= round_key.data[i];
    }
}


static void InvAes128SingleBlock(array_view state, string_view key_schedule)
{
    AddRoundKey(state, LastNBytes(key_schedule, 16));
    key_schedule = TrimRight(key_schedule, 16);

    for (u32 round = 0; round < 9; round++)
    {
        InvShiftRows(state);
        InvSubBytes(state);
        AddRoundKey(state, LastNBytes(key_schedule, 16));
        InvMixColumns(state);
        key_schedule = TrimRight(key_schedule, 16);
    }

    InvShiftRows(state);
    InvSubBytes(state);
    ASSERT(key_schedule.count == 16);
    AddRoundKey(state, key_schedule);
}

static void Aes128SingleBlock(array_view state, string_view key_schedule)
{
    AddRoundKey(state, key_schedule);
    key_schedule = TrimLeft(key_schedule, 16);

    for (u32 round = 0; round < 9; round++)
    {
        SubBytes(state);
        ShiftRows(state);
        MixColumns(state);
        AddRoundKey(state, key_schedule);
        key_schedule = TrimLeft(key_schedule, 16);
    }

    SubBytes(state);
    ShiftRows(state);
    ASSERT(key_schedule.count == 16);
    AddRoundKey(state, key_schedule);
}


static string_view Aes128Cbc(MemoryArena *arena, string_view iv, string_view key, string_view input)
{
    ASSERT(iv.count == 16);
    ASSERT(key.count == 16);

    u32 padded_input_count = (input.count / 16 + 1) * 16;
    u32 pad_byte_count = padded_input_count - input.count;
    u32 pad_byte_value = pad_byte_count - 1;
    array_view padded_input;
    padded_input.count = padded_input_count;
    padded_input.data = ArenaPushArray(arena, padded_input_count, u8);
    WriteStringToMemory(padded_input, input);
    for (u32 i = input.count; i < padded_input.count; i++)
    {
        padded_input.data[i] = pad_byte_value;
    }

    ASSERT(padded_input.count % 16 == 0);
    u32 block_count = padded_input.count / 16;
    string_view previous_block = iv;
    array_view current_block = padded_input;
    current_block.count = 16;

    string_view key_schedule = KeyExpansion(arena, key);

    for (u32 block_number = 0; block_number < block_count; block_number++)
    {
        for (u32 i = 0; i < 16; i++)
        {
            current_block.data[i] ^= previous_block.data[i];
        }

        Aes128SingleBlock(current_block, key_schedule);
        
        previous_block = (string_view)current_block;
        current_block.data += 16;
    }

    return (string_view)padded_input;
}

static string_view InvAes128Cbc(MemoryArena *arena, string_view iv, string_view key, string_view input)
{
    ASSERT(iv.count == 16);
    ASSERT(key.count == 16);
    ASSERT(input.count % 16 == 0);

    array_view result;
    result.count = input.count;
    result.data = ArenaPushArray(arena, result.count, u8);
    WriteStringToMemory(result, input);

    u32 block_count = input.count / 16;
    array_view current_block = LastNBytes(result, 16);
    string_view next_block = current_block;
    next_block.data -= 16;

    string_view key_schedule = KeyExpansion(arena, key);

    for (u32 block_number = 0; block_number < block_count; block_number++)
    {
        InvAes128SingleBlock(current_block, key_schedule);

        if (block_number == block_count-1)
        {
            next_block = iv;
        }
        for (u32 i = 0; i < 16; i++)
        {
            current_block.data[i] ^= next_block.data[i];
        }
        
        next_block.data -= 16;
        current_block.data -= 16;
    }
    

    u32 pad_byte_value = result.data[result.count-1];
    ASSERT(pad_byte_value <= result.count+1);
    ASSERT(pad_byte_value <= 16);
    result.count -= (pad_byte_value + 1);

    return (string_view)result;
}
