#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include "kuznechik.h"
#include "aes.h"

static int popcount_block(const u8 *a, const u8 *b)
{
    int c = 0;

    for (int i = 0; i < 16; i++)
    {
        c += __builtin_popcount((unsigned)(a[i] ^ b[i]));
    }

    return c;
}

static void test_input_bit_flip(const char *name,
                                void (*init)(const u8 *),
                                void (*enc)(const u8 *, u8 *),
                                const u8 *key, size_t key_len)
{
    u8 pt[16] = {0};
    u8 ct0[16], ct1[16], pt1[16];
    init(key);
    enc(pt, ct0);

    double sum = 0;
    int mn = 128, mx = 0;

    for (int bit = 0; bit < 128; bit++)
    {
        memcpy(pt1, pt, 16);
        pt1[bit / 8] ^= (u8)(1u << (bit % 8));
        enc(pt1, ct1);
        int h = popcount_block(ct0, ct1);
        sum += h;
        if (h < mn)
            mn = h;
        if (h > mx)
            mx = h;
    }

    printf("%s,input_bit,%.2f,%d,%d\n", name, sum / 128.0, mn, mx);
    (void)key_len;
}

static void test_key_bit_flip(const char *name,
                              void (*init)(const u8 *),
                              void (*enc)(const u8 *, u8 *),
                              const u8 *key, size_t key_len)
{
    u8 pt[16] = {0};
    u8 ct0[16], ct1[16], k1[32];
    init(key);
    enc(pt, ct0);

    double sum = 0;
    int mn = 128, mx = 0;
    int nbits = (int)(key_len * 8);

    for (int bit = 0; bit < nbits; bit++)
    {
        memcpy(k1, key, key_len);
        k1[bit / 8] ^= (u8)(1u << (bit % 8));
        init(k1);
        enc(pt, ct1);
        int h = popcount_block(ct0, ct1);
        sum += h;
        if (h < mn)
            mn = h;
        if (h > mx)
            mx = h;
    }

    printf("%s,key_bit,%.2f,%d,%d\n", name, sum / nbits, mn, mx);
}

int main(void)
{
    u8 kuz_key[32] = {0};
    u8 aes_key[16] = {0};

    printf("cipher,test,avg_hamming,min,max\n");
    test_input_bit_flip("kuznyechik", kuznechik_init, kuznechik_encrypt, kuz_key, 32);
    test_input_bit_flip("aes128", aes_init, aes_encrypt_block, aes_key, 16);
    test_key_bit_flip("kuznyechik", kuznechik_init, kuznechik_encrypt, kuz_key, 32);
    test_key_bit_flip("aes128", aes_init, aes_encrypt_block, aes_key, 16);

    return 0;
}

/*
    cipher,test,avg_hamming,min,max
    kuznyechik,input_bit,64.67,50,80
    aes128,input_bit,64.53,52,82
    kuznyechik,key_bit,64.24,51,82
    aes128,key_bit,64.13,51,81
*/