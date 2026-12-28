#include "kuznechik.h"
#include <string.h>
/*
вообщем это реализация кузнечика по ГОСТ Р 34.12-2015 а так же обертка ECB + PKCS#7 для сообщений. 
общая идея -> 128-битный блок (16 байт), 256-битный ключ на 32 байта, а так же 10 раундов
шифрование блока - это 9 полных раундов R b abyfkmysq XOR с десятым ключом ->
расшифрование - обратный порядок

*/

static const u8 Pi[256] = {
    0xFC, 0xEE, 0xDD, 0x11, 0xCF, 0x6E, 0x31, 0x16, 0xFB, 0xC4, 0xFA, 0xDA, 0x23, 0xC5, 0x04, 0x4D,
    0xE9, 0x77, 0xF0, 0xDB, 0x93, 0x2E, 0x99, 0xBA, 0x17, 0x36, 0xF1, 0xBB, 0x14, 0xCD, 0x5F, 0xC1,
    0xF9, 0x18, 0x65, 0x5A, 0xE2, 0x5C, 0xEF, 0x21, 0x81, 0x1C, 0x3C, 0x42, 0x8B, 0x01, 0x8E, 0x4F,
    0x05, 0x84, 0x02, 0xAE, 0xE3, 0x6A, 0x8F, 0xA0, 0x06, 0x0B, 0xED, 0x98, 0x7F, 0xD4, 0xD3, 0x1F,
    0xEB, 0x34, 0x2C, 0x51, 0xEA, 0xC8, 0x48, 0xAB, 0xF2, 0x2A, 0x68, 0xA2, 0xFD, 0x3A, 0xCE, 0xCC,
    0xB5, 0x70, 0x0E, 0x56, 0x08, 0x0C, 0x76, 0x12, 0xBF, 0x72, 0x13, 0x47, 0x9C, 0xB7, 0x5D, 0x87,
    0x15, 0xA1, 0x96, 0x29, 0x10, 0x7B, 0x9A, 0xC7, 0xF3, 0x91, 0x78, 0x6F, 0x9D, 0x9E, 0xB2, 0xB1,
    0x32, 0x75, 0x19, 0x3D, 0xFF, 0x35, 0x8A, 0x7E, 0x6D, 0x54, 0xC6, 0x80, 0xC3, 0xBD, 0x0D, 0x57,
    0xDF, 0xF5, 0x24, 0xA9, 0x3E, 0xA8, 0x43, 0xC9, 0xD7, 0x79, 0xD6, 0xF6, 0x7C, 0x22, 0xB9, 0x03,
    0xE0, 0x0F, 0xEC, 0xDE, 0x7A, 0x94, 0xB0, 0xBC, 0xDC, 0xE8, 0x28, 0x50, 0x4E, 0x33, 0x0A, 0x4A,
    0xA7, 0x97, 0x60, 0x73, 0x1E, 0x00, 0x62, 0x44, 0x1A, 0xB8, 0x38, 0x82, 0x64, 0x9F, 0x26, 0x41,
    0xAD, 0x45, 0x46, 0x92, 0x27, 0x5E, 0x55, 0x2F, 0x8C, 0xA3, 0xA5, 0x7D, 0x69, 0xD5, 0x95, 0x3B,
    0x07, 0x58, 0xB3, 0x40, 0x86, 0xAC, 0x1D, 0xF7, 0x30, 0x37, 0x6B, 0xE4, 0x88, 0xD9, 0xE7, 0x89,
    0xE1, 0x1B, 0x83, 0x49, 0x4C, 0x3F, 0xF8, 0xFE, 0x8D, 0x53, 0xAA, 0x90, 0xCA, 0xD8, 0x85, 0x61,
    0x20, 0x71, 0x67, 0xA4, 0x2D, 0x2B, 0x09, 0x5B, 0xCB, 0x9B, 0x25, 0xD0, 0xBE, 0xE5, 0x6C, 0x52,
    0x59, 0xA6, 0x74, 0xD2, 0xE6, 0xF4, 0xB4, 0xC0, 0xD1, 0x66, 0xAF, 0xC2, 0x39, 0x4B, 0x63, 0xB6
};
// Pi — S-box из ГОСТ: нелинейная подстановка каждого байта. Для любого байта x она возвращает Pi[x]

static const u8 Pi_inv[256] = {
    0xA5, 0x2D, 0x32, 0x8F, 0x0E, 0x30, 0x38, 0xC0, 0x54, 0xE6, 0x9E, 0x39, 0x55, 0x7E, 0x52, 0x91,
    0x64, 0x03, 0x57, 0x5A, 0x1C, 0x60, 0x07, 0x18, 0x21, 0x72, 0xA8, 0xD1, 0x29, 0xC6, 0xA4, 0x3F,
    0xE0, 0x27, 0x8D, 0x0C, 0x82, 0xEA, 0xAE, 0xB4, 0x9A, 0x63, 0x49, 0xE5, 0x42, 0xE4, 0x15, 0xB7,
    0xC8, 0x06, 0x70, 0x9D, 0x41, 0x75, 0x19, 0xC9, 0xAA, 0xFC, 0x4D, 0xBF, 0x2A, 0x73, 0x84, 0xD5,
    0xC3, 0xAF, 0x2B, 0x86, 0xA7, 0xB1, 0xB2, 0x5B, 0x46, 0xD3, 0x9F, 0xFD, 0xD4, 0x0F, 0x9C, 0x2F,
    0x9B, 0x43, 0xEF, 0xD9, 0x79, 0xB6, 0x53, 0x7F, 0xC1, 0xF0, 0x23, 0xE7, 0x25, 0x5E, 0xB5, 0x1E,
    0xA2, 0xDF, 0xA6, 0xFE, 0xAC, 0x22, 0xF9, 0xE2, 0x4A, 0xBC, 0x35, 0xCA, 0xEE, 0x78, 0x05, 0x6B,
    0x51, 0xE1, 0x59, 0xA3, 0xF2, 0x71, 0x56, 0x11, 0x6A, 0x89, 0x94, 0x65, 0x8C, 0xBB, 0x77, 0x3C,
    0x7B, 0x28, 0xAB, 0xD2, 0x31, 0xDE, 0xC4, 0x5F, 0xCC, 0xCF, 0x76, 0x2C, 0xB8, 0xD8, 0x2E, 0x36,
    0xDB, 0x69, 0xB3, 0x14, 0x95, 0xBE, 0x62, 0xA1, 0x3B, 0x16, 0x66, 0xE9, 0x5C, 0x6C, 0x6D, 0xAD,
    0x37, 0x61, 0x4B, 0xB9, 0xE3, 0xBA, 0xF1, 0xA0, 0x85, 0x83, 0xDA, 0x47, 0xC5, 0xB0, 0x33, 0xFA,
    0x96, 0x6F, 0x6E, 0xC2, 0xF6, 0x50, 0xFF, 0x5D, 0xA9, 0x8E, 0x17, 0x1B, 0x97, 0x7D, 0xEC, 0x58,
    0xF7, 0x1F, 0xFB, 0x7C, 0x09, 0x0D, 0x7A, 0x67, 0x45, 0x87, 0xDC, 0xE8, 0x4F, 0x1D, 0x4E, 0x04,
    0xEB, 0xF8, 0xF3, 0x3E, 0x3D, 0xBD, 0x8A, 0x88, 0xDD, 0xCD, 0x0B, 0x13, 0x98, 0x02, 0x93, 0x80,
    0x90, 0xD0, 0x24, 0x34, 0xCB, 0xED, 0xF4, 0xCE, 0x99, 0x10, 0x44, 0x40, 0x92, 0x3A, 0x01, 0x26,
    0x12, 0x1A, 0x48, 0x68, 0xF5, 0x81, 0x8B, 0xC7, 0xD6, 0x20, 0x0A, 0x08, 0x00, 0x4C, 0xD7, 0x74
};
// Pi_inv - обратная таблица: Pi_inv[Pi[x]] == x. Нужна для расшифрования
/*
    S-Box дает нелинейность (confusion) и без нее шифр был бы линейным и легко ломался (линейными комбинациями)
*/

static u8 gf_mul(u8 a, u8 b)
// это алгоритм умножения многочленов над GF(2) с приведением по модулю 0xC3 (многочлен x^8 + x^7 + x^6 + x + 1 (из отчета))
{
    u8 p = 0;

    for (int i = 0; i < 8; i++)
    {
        if (b & 1)
        {
            p ^= a;
        }

        u8 hi = a & 0x80;
        a <<= 1;

        if (hi)
        {
            a ^= 0xC3;
        }

        b >>= 1;
    }
    return p;
}
/*
    if (b & 1) p ^= a;          если младший бит b = 1, добавляем a
    u8 hi = a & 0x80;           запоминаем старший бит a до сдвига
    a <<= 1;                    a = a * x

    if (hi) a ^= 0xC3;          если был x^8, редуцируем по m(x)=x^8+x^7+x^6+x+1
        если при сдвиге вылез бит x^8 (hi == 1) — заменяем его на x^7+x^6+x+1, то есть XOR с 0xC3

    b >>= 1;                    переходим к следующему биту b (сдвиг на b)

    это базовая операци для линейного слоя L
    она дорогая (в плане ресурсов -> ест много времени) -> 8 итераций с ветвлением if (hi) на каждом шаге
    и изза этого наивный L медленный
*/

// линейное преобразование
static const u8 L_coef[16] = {148, 32, 133, 16, 194, 192, 1, 251, 1, 192, 194, 16, 133, 32, 148, 1};
/*
    коефиценты первой строки матрицы L из ГОСТ
    остальные строки - циклические сдвиги и поэтму все преобразование реализуеться 16-ю шагами R16

    а эти числа - вектор коеффицентов линейного преобразования L (первоя строка матрицы 16х16 из ГОСТа)
    это 16 элементов поря GF(2^8) записанные в десятичном виде
        148	0x94
        32	0x20
        133	0x85
        16	0x10
        194	0xC2
        192	0xC0
        1	0x01
        251	0xFB
        1	0x01
        192	0xC0
        194	0xC2
        16	0x10
        133	0x85
        32	0x20
        148	0x94
        1	0x01
    
    вектор симетричен относительно середины (кроме последней еденицы - так задано стандартом)
    из них получаеться матрица в кторой первоя строка это вот то что сверху
    а все последующие это просто циклический сдвиг предыдущей
    (то есть фактически все задаеться одной строкой)

    вместо явного умножения на матрицу 16 на 16 используеться эквивалентная форма через 16 шанов R16 
    это как раз и делает L

    Каждый шаг — это одна строка матрицы, а 16 шагов дают полное умножение на A
    коефиценты L_coef - это и есть c_k

    эти числа подобраны так чтобы матрица А была обратимой над GF(2^8) и давала максимальную дифузию
    каждый выхоодной байт зависит от всех 16-ти входных и менять их произвольно нельзя
    тогда либо L перестанет быть обратимым, либо диффузия станет хуже
*/

static void L(u8 *a)
{
    for (int i = 0; i < 16; i++)
    {
        u8 x = 0;
        for (int k = 0; k < 16; k++) x ^= gf_mul(a[k], L_coef[k]);
        memmove(a + 1, a, 15);
        a[0] = x;
    }
}
/*
    вычисление x как XOR 16-ти произведений a[k] * L_coef[k] в GF(2⁸) а затем сдвигаем массив вправо и кладем x в a[0]

    x ^= gf_mul(a[k], L_coef[k]);       линейная комбинация всех 16 байт
    memmove(a + 1, a, 15);              сдвиг: a[0..14] -> a[1..15]
    a[0] = x;                           новый байт в начало

    обеспечивает диффузию
*/

static void L_inv(u8 *a)
{
    for (int i = 0; i < 16; i++)
    {
        u8 first = a[0];
        memmove(a, a + 1, 15);
        a[15] = first;
        u8 x = 0;
        for (int k = 0; k < 16; k++) x ^= gf_mul(a[k], L_coef[k]);
        a[15] = x;
    }
}
/*
    L_inv - обратное преобразование - на каждом шаге сначала циклически сдвигаем массив влево, 
    затем вычисляем линейную комбинацию и записываем ее в a[15]

    ак как последний коэффициент L_coef[15] = 1, это восстанавливает байт, 
    который был «вытеснен» на прямом шаге. 16 таких шагов дают L^-1

    стоит обратить внимание что используется только в R_inv при расшифрованиие и сли L_inv неверна, decrypt(encrypt(x)) не вернёт x
*/

// один раунд R и R_inv
static void R(u8 *state, const u8 *key)
{
    u8 tmp[16];

    for (int i = 0; i < 16; i++)
    {
        tmp[i] = Pi[state[i] ^ key[i]];
    }

    L(tmp);
    memcpy(state, tmp, 16);
}
/*
    полный раунд по гост
        R(a, k) = L(π(a ⊕ k))

    сначала XOR с раундовым ключом, потом S-Box, потом L - именно в таком порядке
*/

static void R_inv(u8 *state, const u8 *key)
{
    u8 tmp[16];
    memcpy(tmp, state, 16);
    L_inv(tmp);
    for (int i = 0; i < 16; i++)
    {
        state[i] = Pi_inv[tmp[i]] ^ key[i];
    }
}
/*
    Обратный раунд: L^-1, затем Pi^-1, затем XOR с тем же ключом
*/

// round_keys и kuznechik_init — развёртка ключа
static u8 round_keys[10][16];
/*
    глобальный массив из 10-ти раундовых ключей по 16 байт 
    важно что он глобальный и поэтому kuznechik_init нужно вызвать перед шифрование/расшифрованием 
    и нельзя одновременно использовать разные ключи в одном процессе без переинициализации
*/

void kuznechik_init(const u8 *master_key)
{
    u8 k1[16], k2[16];

    memcpy(k1, master_key, 16);
    memcpy(k2, master_key + 16, 16);
    memcpy(round_keys[0], k1, 16);
    memcpy(round_keys[1], k2, 16);


    for (int i = 0; i < 4; i++)
    {
        for (int j = 0; j < 8; j++)
        {
            u8 C[16] = {0};
            C[15] = (u8)(8 * i + j + 1);
            L(C);

            u8 tmp[16];

            for (int k = 0; k < 16; k++)
            {
                tmp[k] = k1[k] ^ C[k]; // X
            }

            for (int k = 0; k < 16; k++)
            {
                tmp[k] = Pi[tmp[k]]; // S
            }

            L(tmp); // L

            for (int k = 0; k < 16; k++)
            {
                tmp[k] ^= k2[k]; // ⊕ k2
            }

            memcpy(k2, k1, 16);
            memcpy(k1, tmp, 16);
        }

        memcpy(round_keys[2 * i + 2], k1, 16);
        memcpy(round_keys[2 * i + 3], k2, 16);
    }
}
/*
    memcpy(k1, master_key, 16);                     первая половина ключа
    memcpy(k2, master_key + 16, 16);                вторая половина
    memcpy(round_keys[0], k1, 16);                  K1
    memcpy(round_keys[1], k2, 16);                  K2

    for (int i = 0; i < 4; i++)                     4 группы
    {
        for (int j = 0; j < 8; j++)                 по 8 итераций = 32 всего
        {
            u8 C[16] = {0};
            C[15] = (u8)(8 * i + j + 1);            vec_128(номер итерации)
            L(C);                                   C_i = L(vec_128(i))

            u8 tmp[16];
            for (int k = 0; k < 16; k++)
                tmp[k] = k1[k] ^ C[k];              X: k1 XOR C_i
            for (int k = 0; k < 16; k++)
                tmp[k] = Pi[tmp[k]];                S
            L(tmp);                                 L
            for (int k = 0; k < 16; k++)
                tmp[k] ^= k2[k];                    XOR k2

            memcpy(k2, k1, 16);                     k2 = старый k1
            memcpy(k1, tmp, 16);                    k1 = новый tmp
        }
        memcpy(round_keys[2 * i + 2], k1, 16);      сохраняем очередные два ключа

    мастер-ключ делится на k1 и k2 — это K1 и K2
    32 итерации F, сгруппированные в 4 группы по 8
    на каждой итерации:
        формируется 128-битное число 8i+j+1 (1…32) в последнем байте C[15];
        C_i = L(C) — итерационная константа по ГОСТ;
        tmp = k1 ^ C_i;
        tmp = Pi[tmp];
        tmp = L(tmp);
        tmp ^= k2;
        пара сдвигается: (k2, k1) = (k1, tmp)

    после каждых 8 итераций текущая пара (k1, k2) сохраняется как очередные два раундовых ключа. Итого K1, K2 — исходные, дальше K3, K4, K5, K6, K7, K8, K9, K10
*/

void kuznechik_encrypt(const u8 *plain, u8 *cipher)
{
    memcpy(cipher, plain, 16);

    for (int i = 0; i < 9; i++)
    {
        R(cipher, round_keys[i]); // 9 полных раундов 
    }

    for (int i = 0; i < 16; i++)
    {
        cipher[i] ^= round_keys[9][i]; // финальных XOR с k10
    }
}
/*
    копируем блок, 9 раз применяем R с ключами K1…K9, затем только XOR с K10 — без Pi и L
    Это соответствует ГОСТ: последний раунд — только наложение ключа
*/

void kuznechik_decrypt(const u8 *cipher, u8 *plain)
{
    memcpy(plain, cipher, 16);

    for (int i = 0; i < 16; i++)
    {
        plain[i] ^= round_keys[9][i]; // снятие k10
    }

    for (int i = 8; i >= 0; i--)
    {
        R_inv(plain, round_keys[i]); // обратные раунды k9...k1
    }
}
/*
    сначала XOR с K10, затем 9 обратных раундов R_inv с ключами K9…K1 в обратном порядке
    Так как R_inv обратен R, а XOR обратен сам себе, получаем исходный блок
*/

// ECB + PKCS#7
void encrypt_message(const char *msg, u8 *encrypted, size_t *enc_len)
{
    size_t msg_len = strlen(msg);

    if (msg_len > 1023){ 
        *enc_len = 0; return; 
    }
    // проверка-перестраховка от переполнения pedded[1040] 
    // а decrypt_message() всеравно откажет при enc_len > 1024

    u8 padded[1040];
    memcpy(padded, msg, msg_len);

    size_t pad_len = 16 - (msg_len % 16); // всегда 1..16
    memset(padded + msg_len, pad_len, pad_len); // PKCS#7: все байты равны pad_len
    *enc_len = msg_len + pad_len;

    for (size_t i = 0; i < *enc_len; i += 16)
    {
        kuznechik_encrypt(padded + i, encrypted + i); // ECB: каждый блок независимо
    }
}
/*
    strlen — длина строки без \0
    Проверка > 1023 — чтобы padded[1040] не переполнился (1023 + 16 = 1039, плюс запас)
    pad_len = 16 - (msg_len % 16) — всегда от 1 до 16. Если длина кратна 16, pad_len = 16, добавляется полный блок 0x10 × 16
    memset заполняет хвост значением pad_len
    Цикл по 16 байт шифрует каждый блок отдельно — это ECB

    существуют множество режимов но тут именно ECB - каждый блок независимо от других
*/

void decrypt_message(const u8 *encrypted, size_t enc_len, char *decrypted)
{
    if (enc_len == 0 || (enc_len % 16) != 0 || enc_len > 1024)
    {
        decrypted[0] = '\0';
        return;
    }

    u8 temp[1040];
    for (size_t i = 0; i < enc_len; i += 16)
    {
        kuznechik_decrypt(encrypted + i, temp + i);
    }

    u8 pad_len = temp[enc_len - 1];

    if (pad_len == 0 || pad_len > 16 || pad_len > enc_len)
    {
        decrypted[0] = '\0';
        return;
    }

    for (size_t i = 0; i < pad_len; i++)
    {
        if (temp[enc_len - 1 - i] != pad_len)
        {
            decrypted[0] = '\0';
            return;
        }
    }

    size_t out_len = enc_len - pad_len;
    memcpy(decrypted, temp, out_len);
    decrypted[out_len] = '\0';
}
/*
    Проверки: длина не 0, кратна 16, не больше 1024
    Расшифровываем все блоки в temp
    pad_len — последний байт; должен быть 1…16 и не больше длины
    Проверяем, что все последние pad_len байт равны pad_len — это защита от повреждённого шифртекста
    out_len = enc_len - pad_len, копируем и завершаем строку \0
*/

/*
    Как всё это влияет на шифровку в целом

    Цепочка для одного блока:
        plain
        │
        ├─ XOR K1 → Pi → L        (R с K1)
        ├─ XOR K2 → Pi → L        (R с K2)
        ...
        ├─ XOR K9 → Pi → L        (R с K9)
        └─ XOR K10                (финальный)
        │
        cipher

    Pi даёт нелинейность
    L даёт диффузию между всеми 16 байтами
    R объединяет XOR ключа, S-box и L в один раунд
    kuznechik_init заранее готовит 10 раундовых ключей из 256-битного мастер-ключа; если он неверен — все раунды неверны
    kuznechik_encrypt делает 9 полных раундов и финальный XOR
    kuznechik_decrypt делает всё в обратном порядке: XOR K10, затем R_inv с K9…K1
    encrypt_message/decrypt_message добавляют PKCS#7 и режим ECB, превращая блочный шифр в шифрование строк
*/