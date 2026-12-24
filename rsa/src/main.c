#include <stdio.h>
#include "bigint.h"
#include "bigint_math.h"
#include "rsa.h"

int main(void)
{
    rsa_public_key_t pub;
    rsa_private_key_t priv;

    bigint_from_int(&pub.n, 3233);  // n = 3233
    bigint_from_int(&pub.e, 17);    // e = 17
    bigint_from_int(&priv.n, 3233); // n = 3233
    bigint_from_int(&priv.d, 2753); // d = 2753
    /*
        3233 = 61 * 53. То есть, p = 61, а q = 53

        typedef struct
        {
            bigint_t n; // модуль (p * q)
            bigint_t e; // открытая экспонента (65537)
        } rsa_public_key_t;

        typedef struct
        {
            bigint_t n; // модуль
            bigint_t d; // закрытая экспонента
        } rsa_private_key_t;
    */

    bigint_t message, cipher, decrypted;
    bigint_from_int(&message, 65);
    /*
        задаем сообщение M = 65
    */

    printf("original message:");
    bigint_print_hex(&message);
    /*
        ожидание 0x41 (65 в hex)
    */

    rsa_encrypt(&cipher, &message, &pub);
    bigint_print_hex(&cipher);
    /*
        ожидание 0xAE6 (65 в hex)
    */

    rsa_decrypt(&decrypted, &cipher, &priv);
    printf("decipher: ");
    bigint_print_hex(&decrypted);
    /*
        дешифровка:
            должно быть снова 0x41 (65 в hex)
    */

    if (bigint_cmp(&message, &decrypted) == 0)
    {
        printf("OK\n");
    }
    else
    {
        printf("ERROR\n");
    }

    return 0;
}