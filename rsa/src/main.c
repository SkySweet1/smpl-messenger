#include <stdio.h>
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
    bigint_from_int(&m, 65);          // 0x41

    rsa_encrypt(&c, &m, &pub);        // ожидание 0xAE6
    rsa_decrypt(&back, &c, &priv);    // ожидание 0x41

    printf("message: "); bigint_print_hex(&m);
    printf("cipher:  "); bigint_print_hex(&c);
    printf("back:    "); bigint_print_hex(&back);

    if (bigint_cmp(&m, &back) == 0)
        printf("RSA OK\n");
    else
        printf("RSA ERROR\n");

    // mod_inv: 3^-1 mod 11 = 4
    bigint_t a, mod, inv;
    bigint_from_int(&a, 3);
    bigint_from_int(&mod, 11);

    if (bigint_mod_inv(&inv, &a, &mod)) {
        printf("inv:     "); bigint_print_hex(&inv);  // 0x4
    } else {
        printf("mod_inv ERROR\n");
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