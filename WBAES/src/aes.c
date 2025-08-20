#include "aes.h"
u8 sbox[256];
void initialize_aes_sbox(u8 sbox[256]) {                  //生成s盒
  u8 p = 1, q = 1;                //p为s盒索引，遍历1-255，q为p的逆元，用于计算p位置s盒的值
  
  /* loop invariant: p * q == 1 in the Galois field */
  do {
    /* multiply p by 3 */              //乘0x3，遍历1-255
    p = p ^ (p << 1) ^ (p & 0x80 ? 0x1B : 0);

    /* divide q by 3 (equals multiplication by 0xf6) */   //q除以0x3，为p的逆元
    q ^= q << 1;
    q ^= q << 2;
    q ^= q << 4;
    q ^= q & 0x80 ? 0x09 : 0;

    /* compute the affine transformation */
    u8 xformed = q ^ ROTL8(q, 1) ^ ROTL8(q, 2) ^ ROTL8(q, 3) ^ ROTL8(q, 4);   

    sbox[p] = xformed ^ 0x63;    //计算s盒的值，并存储到sbox[p]中
  } while (p != 1);

  /* 0没有逆元，需要特殊定义 */
  sbox[0] = 0x63;
}


//调试和查看加密算法中的状态矩阵
void printState (u8 in[16]) {
  for(int i=0; i < 4; i++) {
    printf("%.2X %.2X %.2X %.2X\n", in[i], in[i+4], in[i+8], in[i+12]);
  }
  printf("\n");
}



void subBytes (u8 state[16]) {
  for (int i = 0; i < 16; i++)
    state[i] = SBox[state[i]];
}


void shiftRows (u8 state[16]) {
  u8 out[16];
  int shiftTab[16] = {0, 5, 10, 15, 4, 9, 14, 3, 8, 13, 2, 7, 12, 1, 6, 11};
  for (int i = 0; i < 16; i++) {
    out[i] = state[shiftTab[i]];
  }
  memcpy(state, out, sizeof(out));
}

void addRoundKey (u8 state[16], u8 roundKey[16]) {
  for (int i = 0; i < 16; i++)
    state[i] ^= roundKey[i];
}

u8 gMul (u8 a, u8 b) {     //无符号整数一位乘
  u8 p = 0;
  u8 hi_bit_set;

  for (int i = 0; i < 8; i++) {
    if ((b & 1) == 1)
      p ^= a;
    hi_bit_set = (a & 0x80);
    a <<= 1;
    if (hi_bit_set == 0x80)
      a ^= 0x1b;
    b >>= 1;
  }
return p;
}


void mixColumns (u8 state[16]) {
  u8 out[16];
  for (int i = 0; i < 4; i++) {
    out[4*i] = gMul(2, state[4*i]) ^ gMul(3, state[4*i + 1]) ^ state[4*i + 2] ^ state[4*i + 3];
    out[4*i + 1] = state[4*i] ^ gMul(2, state[4*i + 1]) ^ gMul(3, state[4*i + 2]) ^ state[4*i + 3];
    out[4*i + 2] = state[4*i] ^ state[4*i + 1] ^ gMul(2, state[4*i + 2]) ^ gMul(3, state[4*i + 3]);
    out[4*i + 3] = gMul(3, state[4*i]) ^ state[4*i+1] ^ state[4*i + 2] ^ gMul(2, state[4*i + 3]);
  }
  
  memcpy(state, out, sizeof(out));
}



void expandKey (u8 key[16], u8 expandedKey[176]) {
  u8 tmp[4];
  int i = 0;

  for (i = 0; i < 4; i++) {
    expandedKey[4*i] = key[4*i];
    expandedKey[4*i + 1] = key[4*i + 1];
    expandedKey[4*i + 2] = key[4*i + 2];
    expandedKey[4*i + 3] = key[4*i + 3];
  }

  for (i = 4; i < 44; i++) {
    tmp[0] = expandedKey[4*(i-1)];
    tmp[1] = expandedKey[4*(i-1) + 1];
    tmp[2] = expandedKey[4*(i-1) + 2];
    tmp[3] = expandedKey[4*(i-1) + 3];

    if (i % 4 == 0) {
        u8 k = tmp[0];        //（自查）这块int改成了u8
        tmp[0] = SBox[tmp[1]] ^ rCon[i/4];
        tmp[1] = SBox[tmp[2]];
        tmp[2] = SBox[tmp[3]];
        tmp[3] = SBox[k];

    }
    expandedKey[4*i] = expandedKey[4*(i-4)] ^ tmp[0];
    expandedKey[4*i + 1] = expandedKey[4*(i-4) + 1] ^ tmp[1];
    expandedKey[4*i + 2] = expandedKey[4*(i-4) + 2] ^ tmp[2];
    expandedKey[4*i + 3] = expandedKey[4*(i-4) + 3] ^ tmp[3];
  }
}


void aes_128_encrypt (u8 input[16], u8 key[16], u8 output[16]) {
  u8 expandedKey[176];

  expandKey (key, expandedKey);

  for (int i = 0; i < 9; i++) {

    shiftRows (input); 
    shiftRows (expandedKey+16*i);
    addRoundKey (input, expandedKey + 16*i);
    subBytes (input);
    mixColumns (input);

  }
  
  shiftRows (input);
  shiftRows (expandedKey + 144);
  addRoundKey (input, expandedKey + 144);
  subBytes (input);
  addRoundKey (input, expandedKey + 160);
  
  for (int i = 0; i < 16; i++)
    output[i] = input[i];

}




//解密

// Rijndael的有限域GF(2^8)中的乘法
u8 gf_mul(u8 a, u8 b) {
    u8 p = 0;
    u8 hi_bit_set;
    for (int i = 0; i < 8; i++) {
        if (b & 1)
            p ^= a;
        hi_bit_set = a & 0x80;
        a <<= 1;
        if (hi_bit_set)
            a ^= 0x1b; // x^8 + x^4 + x^3 + x + 1
        b >>= 1;
    }
    return p;
}



// InvShiftRows
void InvShiftRows(u8* state) {
    u8 temp;
    // 第1行右移1位
    temp = state[13];
    state[13] = state[9];
    state[9]  = state[5];
    state[5]  = state[1];
    state[1]  = temp;
    // 第2行右移2位
    temp = state[2];
    state[2]  = state[10];
    state[10] = temp;
    temp = state[6];
    state[6]  = state[14];
    state[14] = temp;
    // 第3行右移3位
    temp = state[3];
    state[3]  = state[7];
    state[7]  = state[11];
    state[11] = state[15];
    state[15] = temp;
}

// InvSubBytes
void InvSubBytes(u8* state) {
    for (int i = 0; i < 16; i++) {
        state[i] = SBoxInv[state[i]];
    }
}

// InvMixColumns
void InvMixColumns(u8* state) {
    u8 a[4];
    for (int i = 0; i < 4; i++) {
        a[0] = state[i * 4 + 0];
        a[1] = state[i * 4 + 1];
        a[2] = state[i * 4 + 2];
        a[3] = state[i * 4 + 3];
        state[i * 4 + 0] = gf_mul(a[0], 0x0e) ^ gf_mul(a[1], 0x0b) ^ gf_mul(a[2], 0x0d) ^ gf_mul(a[3], 0x09);
        state[i * 4 + 1] = gf_mul(a[0], 0x09) ^ gf_mul(a[1], 0x0e) ^ gf_mul(a[2], 0x0b) ^ gf_mul(a[3], 0x0d);
        state[i * 4 + 2] = gf_mul(a[0], 0x0d) ^ gf_mul(a[1], 0x09) ^ gf_mul(a[2], 0x0e) ^ gf_mul(a[3], 0x0b);
        state[i * 4 + 3] = gf_mul(a[0], 0x0b) ^ gf_mul(a[1], 0x0d) ^ gf_mul(a[2], 0x09) ^ gf_mul(a[3], 0x0e);
    }
}

// AES解密函数，仅针对前两轮加密
void aes_decrypt(u8* input, u8* output, u8* key) {
    u8 expandedKey[176];
    u8 tempKey[16];

    expandKey(key, expandedKey);

    for (int i = 1; i >= 0; i--) {
        //  逆 mixColumns
        InvMixColumns(input);

        //  逆 subBytes
        InvSubBytes(input);

        //  逆 addRoundKey
        // 需要对 expandedKey 进行 shiftRows
        for (int j = 0; j < 16; j++) {
            tempKey[j] = expandedKey[16 * i + j];
        }
        shiftRows(tempKey); // 对轮密钥进行 shiftRows
        
        addRoundKey(input, tempKey);

        //  逆 shiftRows（对 input）
        InvShiftRows(input);
    }

    // 将解密结果复制到 output
    for (int i = 0; i < 16; i++) {
        output[i] = input[i];
    }
}


