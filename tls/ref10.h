// ref10.h - public domain code copied from supercop repository on github
// https://github.com/floodyberry/supercop/tree/master/crypto_scalarmult/curve25519/ref10
// Implements big int and math ops for working with curve25519 
#pragma once

// NOTE: field element is represented by an array of 10 32-bit integers,
// each integer stores 25 or 26 bits of actual field element.
typedef i32 fe[10];

static u64 load_3(u8 *bytes)
{
    u64 result;
    result = (u64)bytes[0];
    result |= ((u64)bytes[1]) << 8;
    result |= ((u64)bytes[2]) << 16;
    return result;
}

static u64 load_4(u8 *bytes)
{
    u64 result;
    result = (u64)bytes[0];
    result |= ((u64)bytes[1]) << 8;
    result |= ((u64)bytes[2]) << 16;
    result |= ((u64)bytes[3]) << 24;
    return result;
}

static void fe_frombytes(fe h, u8 *bytes)
{
    // NOTE: we assume bytes is a pointer to 256 bit number (i32 x 8)
    i64 h0 = load_4(bytes);
    i64 h1 = load_3(bytes + 4) << 6;
    i64 h2 = load_3(bytes + 7) << 5;
    i64 h3 = load_3(bytes + 10) << 3;
    i64 h4 = load_3(bytes + 13) << 2;
    i64 h5 = load_4(bytes + 16);
    i64 h6 = load_3(bytes + 20) << 7;
    i64 h7 = load_3(bytes + 23) << 5;
    i64 h8 = load_3(bytes + 26) << 4;
    i64 h9 = (load_3(bytes + 29) & 8388607) << 2; // 2^24-1
    i64 carry0;
    i64 carry1;
    i64 carry2;
    i64 carry3;
    i64 carry4;
    i64 carry5;
    i64 carry6;
    i64 carry7;
    i64 carry8;
    i64 carry9;

    carry9 = (h9 + (i64)(1<<24)) >> 25; h0 += carry9 * 19; h9 -= carry9 << 25;
    carry1 = (h1 + (i64)(1<<24)) >> 25; h2 += carry1; h1 -= carry1 << 25;
    carry3 = (h3 + (i64)(1<<24)) >> 25; h4 += carry3; h3 -= carry3 << 25;
    carry5 = (h5 + (i64)(1<<24)) >> 25; h6 += carry5; h5 -= carry5 << 25;
    carry7 = (h7 + (i64)(1<<24)) >> 25; h8 += carry7; h7 -= carry7 << 25;
              
    carry0 = (h0 + (i64)(1<<25)) >> 26; h1 += carry0; h0 -= carry0 << 26;
    carry2 = (h2 + (i64)(1<<25)) >> 26; h3 += carry2; h2 -= carry2 << 26;
    carry4 = (h4 + (i64)(1<<25)) >> 26; h5 += carry4; h4 -= carry4 << 26;
    carry6 = (h6 + (i64)(1<<25)) >> 26; h7 += carry6; h6 -= carry6 << 26;
    carry8 = (h8 + (i64)(1<<25)) >> 26; h9 += carry8; h8 -= carry8 << 26;

    h[0] = h0;
    h[1] = h1;
    h[2] = h2;
    h[3] = h3;
    h[4] = h4;
    h[5] = h5;
    h[6] = h6;
    h[7] = h7;
    h[8] = h8;
    h[9] = h9;
}

static void fe_tobytes(u8 *bytes, fe h)
{
    i32 h0 = h[0];
    i32 h1 = h[1];
    i32 h2 = h[2];
    i32 h3 = h[3];
    i32 h4 = h[4];
    i32 h5 = h[5];
    i32 h6 = h[6];
    i32 h7 = h[7];
    i32 h8 = h[8];
    i32 h9 = h[9];
    i32 q;
    i32 carry0;
    i32 carry1;
    i32 carry2;
    i32 carry3;
    i32 carry4;
    i32 carry5;
    i32 carry6;
    i32 carry7;
    i32 carry8;
    i32 carry9;

    q = (19 * h9 + (((i32)1) << 24)) >> 25;
    q = (h0 + q) >> 26;
    q = (h1 + q) >> 25;
    q = (h2 + q) >> 26;
    q = (h3 + q) >> 25;
    q = (h4 + q) >> 26;
    q = (h5 + q) >> 25;
    q = (h6 + q) >> 26;
    q = (h7 + q) >> 25;
    q = (h8 + q) >> 26;
    q = (h9 + q) >> 25;

    h0 += 19 * q;

    carry0 = h0 >> 26; h1 += carry0; h0 -= carry0 << 26;
    carry1 = h1 >> 25; h2 += carry1; h1 -= carry1 << 25;
    carry2 = h2 >> 26; h3 += carry2; h2 -= carry2 << 26;
    carry3 = h3 >> 25; h4 += carry3; h3 -= carry3 << 25;
    carry4 = h4 >> 26; h5 += carry4; h4 -= carry4 << 26;
    carry5 = h5 >> 25; h6 += carry5; h5 -= carry5 << 25;
    carry6 = h6 >> 26; h7 += carry6; h6 -= carry6 << 26;
    carry7 = h7 >> 25; h8 += carry7; h7 -= carry7 << 25;
    carry8 = h8 >> 26; h9 += carry8; h8 -= carry8 << 26;
    carry9 = h9 >> 25;               h9 -= carry9 << 25;

    bytes[0] = h0 >> 0;
    bytes[1] = h0 >> 8;
    bytes[2] = h0 >> 16;
    bytes[3] = (h0 >> 24) | (h1 << 2);
    bytes[4] = h1 >> 6;
    bytes[5] = h1 >> 14;
    bytes[6] = (h1 >> 22) | (h2 << 3);
    bytes[7] = h2 >> 5;
    bytes[8] = h2 >> 13;
    bytes[9] = (h2 >> 21) | (h3 << 5);
    bytes[10] = h3 >> 3;
    bytes[11] = h3 >> 11;
    bytes[12] = (h3 >> 19) | (h4 << 6);
    bytes[13] = h4 >> 2;
    bytes[14] = h4 >> 10;
    bytes[15] = h4 >> 18;
    bytes[16] = h5 >> 0;
    bytes[17] = h5 >> 8;
    bytes[18] = h5 >> 16;
    bytes[19] = (h5 >> 24) | (h6 << 1);
    bytes[20] = h6 >> 7;
    bytes[21] = h6 >> 15;
    bytes[22] = (h6 >> 23) | (h7 << 3);
    bytes[23] = h7 >> 5;
    bytes[24] = h7 >> 13;
    bytes[25] = (h7 >> 21) | (h8 << 4);
    bytes[26] = h8 >> 4;
    bytes[27] = h8 >> 12;
    bytes[28] = (h8 >> 20) | (h9 << 6);
    bytes[29] = h9 >> 2;
    bytes[30] = h9 >> 10;
    bytes[31] = h9 >> 18;
}

static void fe_add(fe h, fe f, fe g)
{
    i32 f0 = f[0];
    i32 f1 = f[1];
    i32 f2 = f[2];
    i32 f3 = f[3];
    i32 f4 = f[4];
    i32 f5 = f[5];
    i32 f6 = f[6];
    i32 f7 = f[7];
    i32 f8 = f[8];
    i32 f9 = f[9];
    i32 g0 = g[0];
    i32 g1 = g[1];
    i32 g2 = g[2];
    i32 g3 = g[3];
    i32 g4 = g[4];
    i32 g5 = g[5];
    i32 g6 = g[6];
    i32 g7 = g[7];
    i32 g8 = g[8];
    i32 g9 = g[9];
    i32 h0 = f0 + g0;
    i32 h1 = f1 + g1;
    i32 h2 = f2 + g2;
    i32 h3 = f3 + g3;
    i32 h4 = f4 + g4;
    i32 h5 = f5 + g5;
    i32 h6 = f6 + g6;
    i32 h7 = f7 + g7;
    i32 h8 = f8 + g8;
    i32 h9 = f9 + g9;
    h[0] = h0;
    h[1] = h1;
    h[2] = h2;
    h[3] = h3;
    h[4] = h4;
    h[5] = h5;
    h[6] = h6;
    h[7] = h7;
    h[8] = h8;
    h[9] = h9;
}

static void fe_sub(fe h, fe f, fe g)
{
    i32 f0 = f[0];
    i32 f1 = f[1];
    i32 f2 = f[2];
    i32 f3 = f[3];
    i32 f4 = f[4];
    i32 f5 = f[5];
    i32 f6 = f[6];
    i32 f7 = f[7];
    i32 f8 = f[8];
    i32 f9 = f[9];
    i32 g0 = g[0];
    i32 g1 = g[1];
    i32 g2 = g[2];
    i32 g3 = g[3];
    i32 g4 = g[4];
    i32 g5 = g[5];
    i32 g6 = g[6];
    i32 g7 = g[7];
    i32 g8 = g[8];
    i32 g9 = g[9];
    i32 h0 = f0 - g0;
    i32 h1 = f1 - g1;
    i32 h2 = f2 - g2;
    i32 h3 = f3 - g3;
    i32 h4 = f4 - g4;
    i32 h5 = f5 - g5;
    i32 h6 = f6 - g6;
    i32 h7 = f7 - g7;
    i32 h8 = f8 - g8;
    i32 h9 = f9 - g9;
    h[0] = h0;
    h[1] = h1;
    h[2] = h2;
    h[3] = h3;
    h[4] = h4;
    h[5] = h5;
    h[6] = h6;
    h[7] = h7;
    h[8] = h8;
    h[9] = h9;
}

static void fe_0(fe h)
{
    h[0] = 0;
    h[1] = 0;
    h[2] = 0;
    h[3] = 0;
    h[4] = 0;
    h[5] = 0;
    h[6] = 0;
    h[7] = 0;
    h[8] = 0;
    h[9] = 0;
}

static void fe_1(fe h)
{
    h[0] = 1;
    h[1] = 0;
    h[2] = 0;
    h[3] = 0;
    h[4] = 0;
    h[5] = 0;
    h[6] = 0;
    h[7] = 0;
    h[8] = 0;
    h[9] = 0;
}

static void fe_copy(fe h, fe f)
{
    i32 f0 = f[0];
    i32 f1 = f[1];
    i32 f2 = f[2];
    i32 f3 = f[3];
    i32 f4 = f[4];
    i32 f5 = f[5];
    i32 f6 = f[6];
    i32 f7 = f[7];
    i32 f8 = f[8];
    i32 f9 = f[9];
    h[0] = f0;
    h[1] = f1;
    h[2] = f2;
    h[3] = f3;
    h[4] = f4;
    h[5] = f5;
    h[6] = f6;
    h[7] = f7;
    h[8] = f8;
    h[9] = f9;
}

static void fe_cswap(fe f, fe g, b32 b)
{
    i32 f0 = f[0];
    i32 f1 = f[1];
    i32 f2 = f[2];
    i32 f3 = f[3];
    i32 f4 = f[4];
    i32 f5 = f[5];
    i32 f6 = f[6];
    i32 f7 = f[7];
    i32 f8 = f[8];
    i32 f9 = f[9];
    i32 g0 = g[0];
    i32 g1 = g[1];
    i32 g2 = g[2];
    i32 g3 = g[3];
    i32 g4 = g[4];
    i32 g5 = g[5];
    i32 g6 = g[6];
    i32 g7 = g[7];
    i32 g8 = g[8];
    i32 g9 = g[9];
    i32 x0 = f0 ^ g0;
    i32 x1 = f1 ^ g1;
    i32 x2 = f2 ^ g2;
    i32 x3 = f3 ^ g3;
    i32 x4 = f4 ^ g4;
    i32 x5 = f5 ^ g5;
    i32 x6 = f6 ^ g6;
    i32 x7 = f7 ^ g7;
    i32 x8 = f8 ^ g8;
    i32 x9 = f9 ^ g9;
    b = -b;
    x0 &= b;
    x1 &= b;
    x2 &= b;
    x3 &= b;
    x4 &= b;
    x5 &= b;
    x6 &= b;
    x7 &= b;
    x8 &= b;
    x9 &= b;
    f[0] = f0 ^ x0;
    f[1] = f1 ^ x1;
    f[2] = f2 ^ x2;
    f[3] = f3 ^ x3;
    f[4] = f4 ^ x4;
    f[5] = f5 ^ x5;
    f[6] = f6 ^ x6;
    f[7] = f7 ^ x7;
    f[8] = f8 ^ x8;
    f[9] = f9 ^ x9;
    g[0] = g0 ^ x0;
    g[1] = g1 ^ x1;
    g[2] = g2 ^ x2;
    g[3] = g3 ^ x3;
    g[4] = g4 ^ x4;
    g[5] = g5 ^ x5;
    g[6] = g6 ^ x6;
    g[7] = g7 ^ x7;
    g[8] = g8 ^ x8;
    g[9] = g9 ^ x9;
}

static void fe_mul(fe h, fe f, fe g)
{
    i32 f0 = f[0];
    i32 f1 = f[1];
    i32 f2 = f[2];
    i32 f3 = f[3];
    i32 f4 = f[4];
    i32 f5 = f[5];
    i32 f6 = f[6];
    i32 f7 = f[7];
    i32 f8 = f[8];
    i32 f9 = f[9];
    i32 g0 = g[0];
    i32 g1 = g[1];
    i32 g2 = g[2];
    i32 g3 = g[3];
    i32 g4 = g[4];
    i32 g5 = g[5];
    i32 g6 = g[6];
    i32 g7 = g[7];
    i32 g8 = g[8];
    i32 g9 = g[9];
    i32 g1_19 = 19 * g1;
    i32 g2_19 = 19 * g2;
    i32 g3_19 = 19 * g3;
    i32 g4_19 = 19 * g4;
    i32 g5_19 = 19 * g5;
    i32 g6_19 = 19 * g6;
    i32 g7_19 = 19 * g7;
    i32 g8_19 = 19 * g8;
    i32 g9_19 = 19 * g9;
    i32 f1_2 = 2 * f1;
    i32 f3_2 = 2 * f3;
    i32 f5_2 = 2 * f5;
    i32 f7_2 = 2 * f7;
    i32 f9_2 = 2 * f9;
    i64 f0g0 = f0 * (i64)g0;
    i64 f0g1 = f0 * (i64)g1;
    i64 f0g2 = f0 * (i64)g2;
    i64 f0g3 = f0 * (i64)g3;
    i64 f0g4 = f0 * (i64)g4;
    i64 f0g5 = f0 * (i64)g5;
    i64 f0g6 = f0 * (i64)g6;
    i64 f0g7 = f0 * (i64)g7;
    i64 f0g8 = f0 * (i64)g8;
    i64 f0g9 = f0 * (i64)g9;
    
    i64 f1g0    = f1   * (i64)g0;
    i64 f1g1_2  = f1_2 * (i64)g1;
    i64 f1g2    = f1   * (i64)g2;
    i64 f1g3_2  = f1_2 * (i64)g3;
    i64 f1g4    = f1   * (i64)g4;
    i64 f1g5_2  = f1_2 * (i64)g5;
    i64 f1g6    = f1   * (i64)g6;
    i64 f1g7_2  = f1_2 * (i64)g7;
    i64 f1g8    = f1   * (i64)g8;
    i64 f1g9_38 = f1_2 * (i64)g9_19;

    i64 f2g0    = f2 * (i64)g0;
    i64 f2g1    = f2 * (i64)g1;
    i64 f2g2    = f2 * (i64)g2;
    i64 f2g3    = f2 * (i64)g3;
    i64 f2g4    = f2 * (i64)g4;
    i64 f2g5    = f2 * (i64)g5;
    i64 f2g6    = f2 * (i64)g6;
    i64 f2g7    = f2 * (i64)g7;
    i64 f2g8_19 = f2 * (i64)g8_19;
    i64 f2g9_19 = f2 * (i64)g9_19;

    i64 f3g0      = f3   * (i64)g0;
    i64 f3g1_2    = f3_2 * (i64)g1;
    i64 f3g2      = f3   * (i64)g2;
    i64 f3g3_2    = f3_2 * (i64)g3;
    i64 f3g4      = f3   * (i64)g4;
    i64 f3g5_2    = f3_2 * (i64)g5;
    i64 f3g6      = f3   * (i64)g6;
    i64 f3g7_38   = f3_2 * (i64)g7_19;
    i64 f3g8_19   = f3   * (i64)g8_19;
    i64 f3g9_38   = f3_2 * (i64)g9_19;

    i64 f4g0    = f4 * (i64)g0;
    i64 f4g1    = f4 * (i64)g1;
    i64 f4g2    = f4 * (i64)g2;
    i64 f4g3    = f4 * (i64)g3;
    i64 f4g4    = f4 * (i64)g4;
    i64 f4g5    = f4 * (i64)g5;
    i64 f4g6_19 = f4 * (i64)g6_19;
    i64 f4g7_19 = f4 * (i64)g7_19;
    i64 f4g8_19 = f4 * (i64)g8_19;
    i64 f4g9_19 = f4 * (i64)g9_19;

    i64 f5g0      = f5   * (i64)g0;
    i64 f5g1_2    = f5_2 * (i64)g1;
    i64 f5g2      = f5   * (i64)g2;
    i64 f5g3_2    = f5_2 * (i64)g3;
    i64 f5g4      = f5   * (i64)g4;
    i64 f5g5_38   = f5_2 * (i64)g5_19;
    i64 f5g6_19   = f5   * (i64)g6_19;
    i64 f5g7_38   = f5_2 * (i64)g7_19;
    i64 f5g8_19   = f5   * (i64)g8_19;
    i64 f5g9_38   = f5_2 * (i64)g9_19;

    i64 f6g0    = f6 * (i64)g0;
    i64 f6g1    = f6 * (i64)g1;
    i64 f6g2    = f6 * (i64)g2;
    i64 f6g3    = f6 * (i64)g3;
    i64 f6g4_19 = f6 * (i64)g4_19;
    i64 f6g5_19 = f6 * (i64)g5_19;
    i64 f6g6_19 = f6 * (i64)g6_19;
    i64 f6g7_19 = f6 * (i64)g7_19;
    i64 f6g8_19 = f6 * (i64)g8_19;
    i64 f6g9_19 = f6 * (i64)g9_19;

    i64 f7g0      = f7   * (i64)g0;
    i64 f7g1_2    = f7_2 * (i64)g1;
    i64 f7g2      = f7   * (i64)g2;
    i64 f7g3_38   = f7_2 * (i64)g3_19;
    i64 f7g4_19   = f7   * (i64)g4_19;
    i64 f7g5_38   = f7_2 * (i64)g5_19;
    i64 f7g6_19   = f7   * (i64)g6_19;
    i64 f7g7_38   = f7_2 * (i64)g7_19;
    i64 f7g8_19   = f7   * (i64)g8_19;
    i64 f7g9_38   = f7_2 * (i64)g9_19;

    i64 f8g0    = f8 * (i64)g0;
    i64 f8g1    = f8 * (i64)g1;
    i64 f8g2_19 = f8 * (i64)g2_19;
    i64 f8g3_19 = f8 * (i64)g3_19;
    i64 f8g4_19 = f8 * (i64)g4_19;
    i64 f8g5_19 = f8 * (i64)g5_19;
    i64 f8g6_19 = f8 * (i64)g6_19;
    i64 f8g7_19 = f8 * (i64)g7_19;
    i64 f8g8_19 = f8 * (i64)g8_19;
    i64 f8g9_19 = f8 * (i64)g9_19;

    i64 f9g0      = f9   * (i64)g0;
    i64 f9g1_38   = f9_2 * (i64)g1_19;
    i64 f9g2_19   = f9   * (i64)g2_19;
    i64 f9g3_38   = f9_2 * (i64)g3_19;
    i64 f9g4_19   = f9   * (i64)g4_19;
    i64 f9g5_38   = f9_2 * (i64)g5_19;
    i64 f9g6_19   = f9   * (i64)g6_19;
    i64 f9g7_38   = f9_2 * (i64)g7_19;
    i64 f9g8_19   = f9   * (i64)g8_19;
    i64 f9g9_38   = f9_2 * (i64)g9_19;

    i64 h0 = f0g0+f1g9_38+f2g8_19+f3g7_38+f4g6_19+f5g5_38+f6g4_19+f7g3_38+f8g2_19+f9g1_38;
    i64 h1 = f0g1+f1g0   +f2g9_19+f3g8_19+f4g7_19+f5g6_19+f6g5_19+f7g4_19+f8g3_19+f9g2_19;
    i64 h2 = f0g2+f1g1_2 +f2g0   +f3g9_38+f4g8_19+f5g7_38+f6g6_19+f7g5_38+f8g4_19+f9g3_38;
    i64 h3 = f0g3+f1g2   +f2g1   +f3g0   +f4g9_19+f5g8_19+f6g7_19+f7g6_19+f8g5_19+f9g4_19;
    i64 h4 = f0g4+f1g3_2 +f2g2   +f3g1_2 +f4g0   +f5g9_38+f6g8_19+f7g7_38+f8g6_19+f9g5_38;
    i64 h5 = f0g5+f1g4   +f2g3   +f3g2   +f4g1   +f5g0   +f6g9_19+f7g8_19+f8g7_19+f9g6_19;
    i64 h6 = f0g6+f1g5_2 +f2g4   +f3g3_2 +f4g2   +f5g1_2 +f6g0   +f7g9_38+f8g8_19+f9g7_38;
    i64 h7 = f0g7+f1g6   +f2g5   +f3g4   +f4g3   +f5g2   +f6g1   +f7g0   +f8g9_19+f9g8_19;
    i64 h8 = f0g8+f1g7_2 +f2g6   +f3g5_2 +f4g4   +f5g3_2 +f6g2   +f7g1_2 +f8g0   +f9g9_38;
    i64 h9 = f0g9+f1g8   +f2g7   +f3g6   +f4g5   +f5g4   +f6g3   +f7g2   +f8g1   +f9g0   ;

    i64 carry0;
    i64 carry1;
    i64 carry2;
    i64 carry3;
    i64 carry4;
    i64 carry5;
    i64 carry6;
    i64 carry7;
    i64 carry8;
    i64 carry9;

    carry0 = (h0 + (i64)(1<<25)) >> 26; h1 += carry0; h0 -= carry0 << 26;
    carry4 = (h4 + (i64)(1<<25)) >> 26; h5 += carry4; h4 -= carry4 << 26;
    carry1 = (h1 + (i64)(1<<24)) >> 25; h2 += carry1; h1 -= carry1 << 25;
    carry5 = (h5 + (i64)(1<<24)) >> 25; h6 += carry5; h5 -= carry5 << 25;

    carry2 = (h2 + (i64)(1<<25)) >> 26; h3 += carry2; h2 -= carry2 << 26;
    carry6 = (h6 + (i64)(1<<25)) >> 26; h7 += carry6; h6 -= carry6 << 26;
    carry3 = (h3 + (i64)(1<<24)) >> 25; h4 += carry3; h3 -= carry3 << 25;
    carry7 = (h7 + (i64)(1<<24)) >> 25; h8 += carry7; h7 -= carry7 << 25;

    carry4 = (h4 + (i64)(1<<25)) >> 26; h5 += carry4; h4 -= carry4 << 26;
    carry8 = (h8 + (i64)(1<<25)) >> 26; h9 += carry8; h8 -= carry8 << 26;

    carry9 = (h9 + (i64)(1<<24)) >> 25; h0 += carry9 * 19; h9 -= carry9 << 25;
    carry0 = (h0 + (i64)(1<<25)) >> 26; h1 += carry0; h0 -= carry0 << 26;
    
    h[0] = h0;
    h[1] = h1;
    h[2] = h2;
    h[3] = h3;
    h[4] = h4;
    h[5] = h5;
    h[6] = h6;
    h[7] = h7;
    h[8] = h8;
    h[9] = h9;
}

static void fe_sq(fe h,fe f)
{
    i32 f0 = f[0];
    i32 f1 = f[1];
    i32 f2 = f[2];
    i32 f3 = f[3];
    i32 f4 = f[4];
    i32 f5 = f[5];
    i32 f6 = f[6];
    i32 f7 = f[7];
    i32 f8 = f[8];
    i32 f9 = f[9];
    i32 f0_2 = 2 * f0;
    i32 f1_2 = 2 * f1;
    i32 f2_2 = 2 * f2;
    i32 f3_2 = 2 * f3;
    i32 f4_2 = 2 * f4;
    i32 f5_2 = 2 * f5;
    i32 f6_2 = 2 * f6;
    i32 f7_2 = 2 * f7;
    i32 f5_38 = 38 * f5; /* 1.31*2^30 */
    i32 f6_19 = 19 * f6; /* 1.31*2^30 */
    i32 f7_38 = 38 * f7; /* 1.31*2^30 */
    i32 f8_19 = 19 * f8; /* 1.31*2^30 */
    i32 f9_38 = 38 * f9; /* 1.31*2^30 */
    i64 f0f0    = f0   * (i64) f0;
    i64 f0f1_2  = f0_2 * (i64) f1;
    i64 f0f2_2  = f0_2 * (i64) f2;
    i64 f0f3_2  = f0_2 * (i64) f3;
    i64 f0f4_2  = f0_2 * (i64) f4;
    i64 f0f5_2  = f0_2 * (i64) f5;
    i64 f0f6_2  = f0_2 * (i64) f6;
    i64 f0f7_2  = f0_2 * (i64) f7;
    i64 f0f8_2  = f0_2 * (i64) f8;
    i64 f0f9_2  = f0_2 * (i64) f9;
    i64 f1f1_2  = f1_2 * (i64) f1;
    i64 f1f2_2  = f1_2 * (i64) f2;
    i64 f1f3_4  = f1_2 * (i64) f3_2;
    i64 f1f4_2  = f1_2 * (i64) f4;
    i64 f1f5_4  = f1_2 * (i64) f5_2;
    i64 f1f6_2  = f1_2 * (i64) f6;
    i64 f1f7_4  = f1_2 * (i64) f7_2;
    i64 f1f8_2  = f1_2 * (i64) f8;
    i64 f1f9_76 = f1_2 * (i64) f9_38;
    i64 f2f2    = f2   * (i64) f2;
    i64 f2f3_2  = f2_2 * (i64) f3;
    i64 f2f4_2  = f2_2 * (i64) f4;
    i64 f2f5_2  = f2_2 * (i64) f5;
    i64 f2f6_2  = f2_2 * (i64) f6;
    i64 f2f7_2  = f2_2 * (i64) f7;
    i64 f2f8_38 = f2_2 * (i64) f8_19;
    i64 f2f9_38 = f2   * (i64) f9_38;
    i64 f3f3_2  = f3_2 * (i64) f3;
    i64 f3f4_2  = f3_2 * (i64) f4;
    i64 f3f5_4  = f3_2 * (i64) f5_2;
    i64 f3f6_2  = f3_2 * (i64) f6;
    i64 f3f7_76 = f3_2 * (i64) f7_38;
    i64 f3f8_38 = f3_2 * (i64) f8_19;
    i64 f3f9_76 = f3_2 * (i64) f9_38;
    i64 f4f4    = f4   * (i64) f4;
    i64 f4f5_2  = f4_2 * (i64) f5;
    i64 f4f6_38 = f4_2 * (i64) f6_19;
    i64 f4f7_38 = f4   * (i64) f7_38;
    i64 f4f8_38 = f4_2 * (i64) f8_19;
    i64 f4f9_38 = f4   * (i64) f9_38;
    i64 f5f5_38 = f5   * (i64) f5_38;
    i64 f5f6_38 = f5_2 * (i64) f6_19;
    i64 f5f7_76 = f5_2 * (i64) f7_38;
    i64 f5f8_38 = f5_2 * (i64) f8_19;
    i64 f5f9_76 = f5_2 * (i64) f9_38;
    i64 f6f6_19 = f6   * (i64) f6_19;
    i64 f6f7_38 = f6   * (i64) f7_38;
    i64 f6f8_38 = f6_2 * (i64) f8_19;
    i64 f6f9_38 = f6   * (i64) f9_38;
    i64 f7f7_38 = f7   * (i64) f7_38;
    i64 f7f8_38 = f7_2 * (i64) f8_19;
    i64 f7f9_76 = f7_2 * (i64) f9_38;
    i64 f8f8_19 = f8   * (i64) f8_19;
    i64 f8f9_38 = f8   * (i64) f9_38;
    i64 f9f9_38 = f9   * (i64) f9_38;
    i64 h0 = f0f0  +f1f9_76+f2f8_38+f3f7_76+f4f6_38+f5f5_38;
    i64 h1 = f0f1_2+f2f9_38+f3f8_38+f4f7_38+f5f6_38;
    i64 h2 = f0f2_2+f1f1_2 +f3f9_76+f4f8_38+f5f7_76+f6f6_19;
    i64 h3 = f0f3_2+f1f2_2 +f4f9_38+f5f8_38+f6f7_38;
    i64 h4 = f0f4_2+f1f3_4 +f2f2   +f5f9_76+f6f8_38+f7f7_38;
    i64 h5 = f0f5_2+f1f4_2 +f2f3_2 +f6f9_38+f7f8_38;
    i64 h6 = f0f6_2+f1f5_4 +f2f4_2 +f3f3_2 +f7f9_76+f8f8_19;
    i64 h7 = f0f7_2+f1f6_2 +f2f5_2 +f3f4_2 +f8f9_38;
    i64 h8 = f0f8_2+f1f7_4 +f2f6_2 +f3f5_4 +f4f4   +f9f9_38;
    i64 h9 = f0f9_2+f1f8_2 +f2f7_2 +f3f6_2 +f4f5_2;
    i64 carry0;
    i64 carry1;
    i64 carry2;
    i64 carry3;
    i64 carry4;
    i64 carry5;
    i64 carry6;
    i64 carry7;
    i64 carry8;
    i64 carry9;

    carry0 = (h0 + (i64) (1<<25)) >> 26; h1 += carry0; h0 -= carry0 << 26;
    carry4 = (h4 + (i64) (1<<25)) >> 26; h5 += carry4; h4 -= carry4 << 26;

    carry1 = (h1 + (i64) (1<<24)) >> 25; h2 += carry1; h1 -= carry1 << 25;
    carry5 = (h5 + (i64) (1<<24)) >> 25; h6 += carry5; h5 -= carry5 << 25;

    carry2 = (h2 + (i64) (1<<25)) >> 26; h3 += carry2; h2 -= carry2 << 26;
    carry6 = (h6 + (i64) (1<<25)) >> 26; h7 += carry6; h6 -= carry6 << 26;

    carry3 = (h3 + (i64) (1<<24)) >> 25; h4 += carry3; h3 -= carry3 << 25;
    carry7 = (h7 + (i64) (1<<24)) >> 25; h8 += carry7; h7 -= carry7 << 25;

    carry4 = (h4 + (i64) (1<<25)) >> 26; h5 += carry4; h4 -= carry4 << 26;
    carry8 = (h8 + (i64) (1<<25)) >> 26; h9 += carry8; h8 -= carry8 << 26;

    carry9 = (h9 + (i64) (1<<24)) >> 25; h0 += carry9 * 19; h9 -= carry9 << 25;

    carry0 = (h0 + (i64) (1<<25)) >> 26; h1 += carry0; h0 -= carry0 << 26;

    h[0] = h0;
    h[1] = h1;
    h[2] = h2;
    h[3] = h3;
    h[4] = h4;
    h[5] = h5;
    h[6] = h6;
    h[7] = h7;
    h[8] = h8;
    h[9] = h9;
}

// h = f * 121666
static void fe_mul121666(fe h, fe f)
{
    i32 f0 = f[0];
    i32 f1 = f[1];
    i32 f2 = f[2];
    i32 f3 = f[3];
    i32 f4 = f[4];
    i32 f5 = f[5];
    i32 f6 = f[6];
    i32 f7 = f[7];
    i32 f8 = f[8];
    i32 f9 = f[9];
    i64 h0 = f0 * (i64)121666;
    i64 h1 = f1 * (i64)121666;
    i64 h2 = f2 * (i64)121666;
    i64 h3 = f3 * (i64)121666;
    i64 h4 = f4 * (i64)121666;
    i64 h5 = f5 * (i64)121666;
    i64 h6 = f6 * (i64)121666;
    i64 h7 = f7 * (i64)121666;
    i64 h8 = f8 * (i64)121666;
    i64 h9 = f9 * (i64)121666;
    i64 carry0;
    i64 carry1;
    i64 carry2;
    i64 carry3;
    i64 carry4;
    i64 carry5;
    i64 carry6;
    i64 carry7;
    i64 carry8;
    i64 carry9;

    carry9 = (h9 + (i64)(1<<24)) >> 25; h0 += carry9 * 19; h9 -= carry9 << 25;
    carry1 = (h1 + (i64)(1<<24)) >> 25; h2 += carry1; h1 -= carry1 << 25;
    carry3 = (h3 + (i64)(1<<24)) >> 25; h4 += carry3; h3 -= carry3 << 25;
    carry5 = (h5 + (i64)(1<<24)) >> 25; h6 += carry5; h5 -= carry5 << 25;
    carry7 = (h7 + (i64)(1<<24)) >> 25; h8 += carry7; h7 -= carry7 << 25;
    
    carry0 = (h0 + (i64)(1<<25)) >> 26; h1 += carry0; h0 -= carry0 << 26;
    carry2 = (h2 + (i64)(1<<25)) >> 26; h3 += carry2; h2 -= carry2 << 26;
    carry4 = (h4 + (i64)(1<<25)) >> 26; h5 += carry4; h4 -= carry4 << 26;
    carry6 = (h6 + (i64)(1<<25)) >> 26; h7 += carry6; h6 -= carry6 << 26;
    carry8 = (h8 + (i64)(1<<25)) >> 26; h9 += carry8; h8 -= carry8 << 26;

    h[0] = h0;
    h[1] = h1;
    h[2] = h2;
    h[3] = h3;
    h[4] = h4;
    h[5] = h5;
    h[6] = h6;
    h[7] = h7;
    h[8] = h8;
    h[9] = h9;
}

static void fe_invert(fe out, fe z)
{
    fe t0;
    fe t1;
    fe t2;
    fe t3;
    i32 i;
    fe_sq(t0,z); for (i = 1;i < 1;++i) fe_sq(t0,t0);
    fe_sq(t1,t0); for (i = 1;i < 2;++i) fe_sq(t1,t1);
    fe_mul(t1,z,t1);
    fe_mul(t0,t0,t1);
    fe_sq(t2,t0); for (i = 1;i < 1;++i) fe_sq(t2,t2);
    fe_mul(t1,t1,t2);
    fe_sq(t2,t1); for (i = 1;i < 5;++i) fe_sq(t2,t2);
    fe_mul(t1,t2,t1);
    fe_sq(t2,t1); for (i = 1;i < 10;++i) fe_sq(t2,t2);
    fe_mul(t2,t2,t1);
    fe_sq(t3,t2); for (i = 1;i < 20;++i) fe_sq(t3,t3);
    fe_mul(t2,t3,t2);
    fe_sq(t2,t2); for (i = 1;i < 10;++i) fe_sq(t2,t2);
    fe_mul(t1,t2,t1);
    fe_sq(t2,t1); for (i = 1;i < 50;++i) fe_sq(t2,t2);
    fe_mul(t2,t2,t1);
    fe_sq(t3,t2); for (i = 1;i < 100;++i) fe_sq(t3,t3);
    fe_mul(t2,t3,t2);
    fe_sq(t2,t2); for (i = 1;i < 50;++i) fe_sq(t2,t2);
    fe_mul(t1,t2,t1);
    fe_sq(t1,t1); for (i = 1;i < 5;++i) fe_sq(t1,t1);
    fe_mul(out,t1,t0);
}

i32 crypto_scalarmult(u8 *q, u8 *n, u8 *p)
{
    u8 e[32];
    i32 i;
    fe x1;
    fe x2;
    fe z2;
    fe x3;
    fe z3;
    fe tmp0;
    fe tmp1;
    i32 pos;
    u32 swap;
    u32 b;

    for (i32 i = 0; i < 32; i++)
    {
        e[i] = n[i];
    }
    e[0] &= 248;
    e[31] &= 127;
    e[31] |= 64;
    fe_frombytes(x1, p);
    fe_1(x2);
    fe_0(z2);
    fe_copy(x3, x1);
    fe_1(z3);

    swap = 0;
    for (pos = 254; pos >= 0; pos--)
    {
        b = e[pos / 8] >> (pos & 7);
        b &= 1;
        swap ^= b;
        fe_cswap(x2, x3, swap);
        fe_cswap(z2, z3, swap);
        swap = b;

        //
        fe_sub(tmp0, x3, z3);
        fe_sub(tmp1, x2, z2);
        fe_add(x2, x2, z2);
        fe_add(z2, x3, z3);
        fe_mul(z3, tmp0, x2);
        fe_mul(z2, z2, tmp1);
        fe_sq(tmp0, tmp1);
        fe_sq(tmp1, x2);
        fe_add(x3, z3, z2);
        fe_sub(z2, z3, z2);
        fe_mul(x2, tmp1, tmp0);
        fe_sub(tmp1, tmp1, tmp0);
        fe_sq(z2, z2);
        fe_mul121666(z3, tmp1);
        fe_sq(x3, x3);
        fe_add(tmp0, tmp0, z3);
        fe_mul(z3, x1, z2);
        fe_mul(z2, tmp1, tmp0);
    }
    fe_cswap(x2, x3, swap);
    fe_cswap(z2, z3, swap);

    fe_invert(z2, z2);
    fe_mul(x2, x2, z2);
    fe_tobytes(q, x2);
    return 0;
}
