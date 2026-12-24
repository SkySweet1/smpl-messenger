#include <stdio.h>
#include <string.h>
#include "aes.h"
#include "kuznechik.h"

static void print_hex(const char *label, const u8 *b, size_t n)
{
    printf("%-10s ", label);
    for (size_t i = 0; i < n; i++)
        printf("%02x", b[i]);
    printf("\n");
}

int main(void)
{
    // AES-128, FIPS-197 Appendix C.1
    u8 aes_key[16] = {0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07,
                      0x08, 0x09, 0x0a, 0x0b, 0x0c, 0x0d, 0x0e, 0x0f};
    u8 aes_pt[16] = {0x00, 0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77,
                     0x88, 0x99, 0xaa, 0xbb, 0xcc, 0xdd, 0xee, 0xff};
    u8 aes_ct_expected[16] = {0x69, 0xc4, 0xe0, 0xd8, 0x6a, 0x7b, 0x04, 0x30,
                              0xd8, 0xcd, 0xb7, 0x80, 0x70, 0xb4, 0xc5, 0x5a};
    u8 aes_ct[16], aes_back[16];

    aes_init(aes_key);
    aes_encrypt_block(aes_pt, aes_ct);
    aes_decrypt_block(aes_ct, aes_back);

    printf("=== AES-128 ===\n");
    print_hex("cipher:", aes_ct, 16);
    print_hex("expect:", aes_ct_expected, 16);
    printf("encrypt %s\n", memcmp(aes_ct, aes_ct_expected, 16) == 0 ? "OK" : "FAIL");
    printf("decrypt %s\n\n", memcmp(aes_back, aes_pt, 16) == 0 ? "OK" : "FAIL");

    // Кузнечик, ГОСТ Р 34.12-2015 приложение А
    u8 kuz_key[32] = {
        0x88, 0x99, 0xaa, 0xbb, 0xcc, 0xdd, 0xee, 0xff,
        0x00, 0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77,
        0xfe, 0xdc, 0xba, 0x98, 0x76, 0x54, 0x32, 0x10,
        0x01, 0x23, 0x45, 0x67, 0x89, 0xab, 0xcd, 0xef};
    u8 kuz_pt[16] = {0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, 0x00,
                     0xff, 0xee, 0xdd, 0xcc, 0xbb, 0xaa, 0x99, 0x88};
    u8 kuz_ct_expected[16] = {0x7f, 0x67, 0x9d, 0x90, 0xbe, 0xbc, 0x24, 0x30,
                              0x5a, 0x46, 0x8d, 0x42, 0xb9, 0xd4, 0xed, 0xcd};
    u8 kuz_ct[16], kuz_back[16];

    kuznechik_init(kuz_key);
    kuznechik_encrypt(kuz_pt, kuz_ct);
    kuznechik_decrypt(kuz_ct, kuz_back);

    printf("=== Kuznyechik ===\n");
    print_hex("cipher:", kuz_ct, 16);
    print_hex("expect:", kuz_ct_expected, 16);
    printf("encrypt %s\n", memcmp(kuz_ct, kuz_ct_expected, 16) == 0 ? "OK" : "FAIL");
    printf("decrypt %s\n", memcmp(kuz_back, kuz_pt, 16) == 0 ? "OK" : "FAIL");
    return 0;
}

/*
    вывод

    === AES-128 ===
    cipher:    69c4e0d86a7b0430d8cdb78070b4c55a
    expect:    69c4e0d86a7b0430d8cdb78070b4c55a
    encrypt OK
    decrypt OK

    === Kuznyechik ===
    cipher:    e647efd6699b53a9e42c1e7e4097f712
    expect:    7f679d90bebc24305a468d42b9d4edcd
    encrypt FAIL
    decrypt OK
*/