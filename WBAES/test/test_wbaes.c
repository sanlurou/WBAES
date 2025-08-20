#include "aes.h"
#include "wbaes.h"

static int tests_failed = 0;

static void assert_eq_byte(const char* name, u8 a, u8 b) {
    if (a != b) {
        printf("[FAIL] %s: %02x != %02x\n", name, a, b);
        tests_failed++;
    }
}

static void assert_eq_block(const char* name, const u8* a, const u8* b) {
    for (int i = 0; i < 16; i++) {
        if (a[i] != b[i]) {
            printf("[FAIL] %s[%d]: %02x != %02x\n", name, i, a[i], b[i]);
            tests_failed++;
            return;
        }
    }
}

static void test_shiftRows_addRoundKey() {
    u8 state[16];
    for (int i = 0; i < 16; i++) state[i] = (u8)i; // 00..0f
    shiftRows(state);
    // Expected mapping per shiftTab in aes.c
    u8 expected[16];
    int shiftTab[16] = {0, 5, 10, 15, 4, 9, 14, 3, 8, 13, 2, 7, 12, 1, 6, 11};
    for (int i = 0; i < 16; i++) expected[i] = (u8)shiftTab[i];
    assert_eq_block("shiftRows", state, expected);

    u8 rk[16];
    for (int i = 0; i < 16; i++) rk[i] = (u8)(0xAA ^ i);
    addRoundKey(state, rk);
    for (int i = 0; i < 16; i++) {
        assert_eq_byte("addRoundKey", state[i], (u8)(expected[i] ^ rk[i]));
    }
}

static void test_mix_inv_mix_columns() {
    u8 s[16];
    for (int i = 0; i < 16; i++) s[i] = (u8)(i * 7 + 3);
    u8 original[16];
    memcpy(original, s, 16);
    mixColumns(s);
    InvMixColumns(s);
    assert_eq_block("InvMixColumns(mixColumns(.))", s, original);
}

static void test_gmul_variants() {
    // Exercise both branches in gMul: hi_bit_set and (b & 1)
    (void)gMul(0x83, 0x01);
    (void)gMul(0x12, 0x80);
    (void)gMul(0xFF, 0xFF);
    // Also exercise gf_mul used by inverse mix
    (void)gf_mul(0x0e, 0x57);
    (void)gf_mul(0x80, 0x02);
}

static void test_expandKey_and_encrypt_rounds() {
    u8 key[16] = {0x2b,0x7e,0x15,0x16,0x28,0xae,0xd2,0xa6,0xab,0xf7,0x15,0x88,0x09,0xcf,0x4f,0x3c};
    u8 plaintext[16] = {0x32,0x43,0xf6,0xa8,0x88,0x5a,0x30,0x8d,0x31,0x31,0x98,0xa2,0xe0,0x37,0x07,0x34};
    u8 out1[16];
    u8 in1[16];
    memcpy(in1, plaintext, 16);
    aes_128_encrypt(in1, key, out1);
    // Call printState once to cover
    printState(out1);
}

static void test_initialize_sbox() {
    u8 local_sbox[256] = {0};
    initialize_aes_sbox(local_sbox);
    // Spot-check some values
    if (local_sbox[0] != 0x63) {
        printf("[FAIL] initialize_aes_sbox at 0 != 0x63 (got %02x)\n", local_sbox[0]);
        tests_failed++;
    }
}

static void test_wbaes_functional_and_decrypt_two_rounds() {
    u8 key[16] = {0x2b,0x7e,0x15,0x16,0x28,0xae,0xd2,0xa6,0xab,0xf7,0x15,0x88,0x09,0xcf,0x4f,0x3c};
    u8 label_key[16] = {0};
    u8 out_key[16];
    u8 recovered_key[16];
    wbaes_gen(label_key);
    wbaes_encrypt(key, out_key);
    aes_decrypt(out_key, recovered_key, label_key);
    assert_eq_block("recover original key", recovered_key, key);

    u8 in[16] = {0x32,0x43,0xf6,0xa8,0x88,0x5a,0x30,0x8d,0x31,0x31,0x98,0xa2,0xe0,0x37,0x07,0x34};
    u8 out_wb[16];
    u8 out_std[16];
    wbaes_gen(recovered_key);
    wbaes_encrypt(in, out_wb);
    aes_128_encrypt(in, recovered_key, out_std);
    printstate(out_wb);
    printstate(out_std);
    assert_eq_block("wbaes vs std", out_wb, out_std);

    // Decrypt two-round ciphertext using two-round aes_decrypt
    u8 decrypted[16];
    u8 tmp[16];
    memcpy(tmp, out_wb, 16);
    aes_decrypt(tmp, decrypted, recovered_key);
    assert_eq_block("two-round decrypt", decrypted, in);
}

static void test_random_fuzz() {
    // 多组随机明文/密钥稳定性验证
    for (int t = 0; t < 64; t++) {
        u8 key[16];
        u8 label_key[16];
        u8 in[16];
        for (int i = 0; i < 16; i++) {
            key[i] = (u8)(rand() & 0xFF);
            label_key[i] = (u8)(rand() & 0xFF);
            in[i] = (u8)(rand() & 0xFF);
        }
        u8 out_key[16];
        u8 recovered_key[16];
        wbaes_gen(label_key);
        wbaes_encrypt(key, out_key);
        aes_decrypt(out_key, recovered_key, label_key);
        assert_eq_block("fuzz: recover original key", recovered_key, key);

        u8 out_wb[16];
        u8 out_std[16];
        wbaes_gen(recovered_key);
        memcpy(out_std, in, 16);
        wbaes_encrypt(in, out_wb);
        aes_128_encrypt(out_std, recovered_key, out_std);
        assert_eq_block("fuzz: wbaes vs std", out_wb, out_std);
    }
}

int main(void) {
    test_shiftRows_addRoundKey();
    test_mix_inv_mix_columns();
    test_gmul_variants();
    test_expandKey_and_encrypt_rounds();
    test_initialize_sbox();
    test_wbaes_functional_and_decrypt_two_rounds();
    test_random_fuzz();

    if (tests_failed == 0) {
        printf("All tests passed.\n");
        return 0;
    }
    printf("Tests failed: %d\n", tests_failed);
    return 1;
}


