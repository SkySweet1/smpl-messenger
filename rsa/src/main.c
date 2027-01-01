#include <stdio.h>
#include <string.h>
#include "bigint.h"
#include "bigint_math.h"
#include "rsa.h"

int main(void)
{
    // toy RSA: p=61, q=53, n=3233, e=17, d=2753
    rsa_public_key_t pub;
    rsa_private_key_t priv;

    bigint_from_int(&pub.n, 3233);
    bigint_from_int(&pub.e, 17);
    bigint_from_int(&priv.n, 3233);
    bigint_from_int(&priv.d, 2753);

    bigint_t m, c, back;
    bigint_from_int(&m, 65); // 0x41

    rsa_encrypt(&c, &m, &pub);     // ожидание 0xAE6
    rsa_decrypt(&back, &c, &priv); // ожидание 0x41

    printf("message: ");
    bigint_print_hex(&m);
    printf("cipher:  ");
    bigint_print_hex(&c);
    printf("back:    ");
    bigint_print_hex(&back);

    if (bigint_cmp(&m, &back) == 0)
        printf("RSA OK\n");
    else
        printf("RSA ERROR\n");

    // mod_inv: 3^-1 mod 11 = 4
    bigint_t a, mod, inv;
    bigint_from_int(&a, 3);
    bigint_from_int(&mod, 11);

    if (bigint_mod_inv(&inv, &a, &mod))
    {
        printf("inv:     ");
        bigint_print_hex(&inv); // 0x4
    }
    else
    {
        printf("mod_inv ERROR\n");
    }

    /* keygen: 256-битный ключ */
    printf("generating 256-bit key...\n");

    // глобальные переменные для хранения ключей
    rsa_public_key_t gpub;
    rsa_private_key_t gpriv;

    // генерируем ключи
    if (rsa_generate_keys(&gpub, &gpriv, 256))
    {
        printf("keygen OK\n");

        uint8_t sk[16] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16};

        int nb = rsa_key_bytes(&gpub.n); // количество байт в модуле n

        uint8_t ct[64], dec[64];

        rsa_encrypt_bytes(ct, nb, sk, 16, &gpub);
        rsa_decrypt_bytes(dec, nb, ct, nb, &gpriv);

        printf("session key roundtrip: %s\n", memcmp(dec + nb - 16, sk, 16) == 0 ? "OK" : "FAIL");
    }
    else
    {
        printf("keygen FAIL\n");
    }

    return 0;
}
/*
    message: 0x41
    cipher:  0xAE6
    back:    0x41
    RSA OK
    inv:     0x4
*/

/*
    generating 256-bit key...
    keygen OK
    session key roundtrip: OK
*/