#include "bigint.h"
#include <stdio.h>
#include <string.h>

void bigint_init(bigint_t *number)
{
    memset(number->limbs, 0, sizeof(number->limbs));

    number->length = 0;
}
/*
функция обнуление числа
т е в С локальные переменные не обнуляються автоматически,
перед любыми математическими операциями нужно явно обнулить что-либо

memset(number->limbs, 0, sizeof(number->limbs));
- это зануление всего массива limbs в ктором храняться 32-х битные куски нашего огромного числа

number->limbs               это массив из 128 элементов по 32 бита каждый
sizeof(number->limbs)       вычисляет полный размер этого массива в байтах
memset()                    заполняет всю память нулями (0x00)

number->length = 0 -> обнуляет длину числа
length - показвает сколько слов реально используеться

если просто обнулить память то программа не поймет что число равно нулю
для нее это может быть число размером в 4096 бит (128 слов), где все старшие цифры - это нули
установив length = 0, мы как бы подразумевает - "это число ноль и оно занимает 0 ячеек памяти"

в итоге когда мы пишем
    bigint_t my_number;
    bigint_init(&my_number);

    в памяти создаеться структура в которой все 128 ячеек (limbs) заполненны нулями (0x00000000)
    length = 0;

    и число готово к тому чтобы в него чтото записали

    а вот без этой функции программа пыталась бы сложить новы bigint
    с мусорными числами из оперативной памяти и результат был бы непредстазуемым и скорее всего программа упала бы с ошибкой
*/

void bigint_from_int(bigint_t *number, uint64_t value)
{
    bigint_init(number);

    number->limbs[0] = (uint32_t)(value & 0xFFFFFFFF);
    number->limbs[1] = (uint32_t)(value >> 32);
    number->length = (number->limbs[1] != 0) ? 2 : (number->limbs[0] != 0 ? 1 : 0);
}
/*
функция первода обычного 64-битного числа в формат bigint
она нужна для того чтобы загружать в систему bigint маленькие числа

число value = 0x1122334455667788 (это 64 бита).

bigint_init(number)
сначала очищаем структуру, чтобы в ней не было мусора.
Разбиваем 64 бита на два 32-битных куска:
    value & 0xFFFFFFFF оставляет только младшие 32 бита.
    0x1122334455667788 & 0xFFFFFFFF = 0x55667788. Это ложится в limbs[0].

    value >> 32 сдвигает число вправо на 32 бита, отбрасывая младшую половину.
    0x1122334455667788 >> 32 = 0x11223344. Это ложится в limbs[1].

Определяем длину (length):
    использовал тернарный оператор ? ::
        Если старшее слово (limbs[1]) не равно нулю — значит, число занимает 2 слова (length = 2).
        Иначе (если limbs[1] == 0) — проверяем младшее слово. Если оно не ноль — число занимает 1 слово (length = 1).
        Если оба слова нули — число равно 0 (length = 0).
*/

void bigint_copy(bigint_t *dest, const bigint_t *src)
{
    memcpy(dest->limbs, src->limbs, sizeof(src->limbs));

    dest->length = src->length;
}
/*
копирует одно огромное число src в другое dest на уровне процессора

в bigint нельзя просто написать a = b поскольку это скопирует только указатели или выдаст ошибку
чтобы перенести значение из одной переменно в другую надо использовать bigint_copy
*/

int bigint_cmp(const bigint_t *number_A, const bigint_t *number_B)
{
    if (number_A->length > number_B->length)
    {
        return 1;
    }

    if (number_A->length < number_B->length)
    {
        return -1;
    }

    for (int i = number_A->length - 1; i >= 0; i--)
    {
        if (number_A->limbs[i] > number_B->limbs[i])
        {
            return 1;
        }

        if (number_A->limbs[i] < number_B->limbs[i])
        {
            return -1;
        }
    }

    return 0;
}
/*
сравнивает два числа и говорит кто из них больше
    возвращает
        1   если A > B
        -1  если A < B
        0   если равны

    if(number_A->length > number_B->length) return 1;
    if(number_A->length < number_B->length) return -1;
        если одно число занимает три ячейки в другое 2 - то перво точно больше и дальше не смотрим на сами цифры
        это оптимизация

    for(int i = number_A->length - 1; i >= 0; i--){
        если длины равно то начинаеться сравнение их с самого старшего разряда (справа налево по массиву то есть от length -1 до 0)

        внутри цикла находим первое несовпадение и сразу же возвращаем победителя
        если цикл дошел до конца и ничего не найдено - значит числа абсолютно одинаковые и возвращаеться 0
*/

int bigint_is_zero(const bigint_t *number)
{
    return number->length == 0;
}
/*
функия проверяет равно ли число нулю, она возвращает 1 если истинна и 0 если ложь

return number->length == 0;
    number->length - это поле структуры которое зранит сколько 32-х битный слов реально занимает число

    идет проверка - если length равен нулю то выраение number->length == 0 дает истинну (1)
    если больше нуля то выражение дает 0 - ложь

вообще эта функция нужна
    для читаемости кода
        (ну это понятно почему)
    для безопасности
        мы можем хранить длинуу в length сейчас
        а после, мы можем хранить ее иначе или добавить отрицательные числа и если мы поменяем внутренне устройство структуры, нам придеться искать по всему коду проверки number->length == 0 и менять их
        а если мы используем вот такую функцию то нужно будет изменить ее одну
    производительность
        можно было бы реализовать чуть чуть по другому и проверять все 128 ячеек памяти
            for(int i = 0; i < 128; i++){
                if(number->limbs[i] != 0){
                    return 0;
                }
            }
        и это заняло бы 128 операций что оказваеться медленно
        а проверка length == 0 - это одна мнгновенная операция

    так же в самом RSA эта функция нужно для защиты от деления на ноль, циклы в алгоритмах евклида и возведение в степень по модулю

*/

void bigint_add(bigint_t *result, const bigint_t *number_A, const bigint_t *number_B)
{
    bigint_t tmp;
    bigint_init(&tmp);

    int max_len = (number_A->length > number_B->length) ? number_A->length : number_B->length;

    uint64_t carry = 0;

    for (int i = 0; i < BIGINT_LIMBS && (i < max_len || carry); i++)
    {
        uint64_t sum = carry;

        if (i < number_A->length)
            sum += number_A->limbs[i];

        if (i < number_B->length)
            sum += number_B->limbs[i];

        tmp.limbs[i] = (uint32_t)sum;

        carry = sum >> 32;

        tmp.length = i + 1;
    }

    while (tmp.length > 0 && tmp.limbs[tmp.length - 1] == 0)
    {
        tmp.length--;
    }

    *result = tmp;
}
/*
функция сложения
идет слева направо (от младших слов к старшим), складываем соответствующие слова и
переносим еденицу в следующий разряд если сумма превысила 32 бита

функция складывает два больших числа и записывает результат в result
работает по принципу сложения в столбик, но не по десятичным цифрам, а по 32-битным словам

bigint_init(&tmp);
    сначала обнуляем результат, чтобы там не было мусора из памяти

int max_len
    находим длину самого длинного числа из двух
    это нужно чтобы знать, сколько итераций цикла нам точно придется сделать
    если одно число короче, мы просто будем добавлять к нему нули (пропуская его в if)

uint64_t carry = 0;
    это самая важная переменная - перенос (carry)
    максимальная сумма двух 32-битных чисел + перенос = 0xFFFFFFFF + 0xFFFFFFFF + 1 = 0x1FFFFFFF
    это число не влезает в 32 бита! если бы мы использовали uint32_t, произошло бы переполнение и мы потеряли бы старший бит
    в 64 битах это число помещается с огромным запасом, поэтому перенос мы просто сдвигаем вправо

or (int i = 0; i < max_len || carry; i++)
    идем от младших слов к старшим (little-endian)
    условие || carry - это гениальная защита от переполнения на самом последнем шаге

uint64_t sum = carry;
    начинаем сумму с переноса с предыдущего шага (на первом шаге он равен 0)

if (i < number_A->length) sum += number_A->limbs[i];
if (i < number_B->length) sum += number_B->limbs[i];
    если у числа еще есть слова на этой позиции, добавляем их к сумме
    если число короче, мы просто пропускаем этот if, что равносильно добавлению нуля

tmp.limbs[i] = (uint32_t)(sum & 0xFFFFFFFF);
    в результат записываем только младшие 32 бита суммы
    маска 0xFFFFFFFF отрезает всё, что выше 32 бит

carry = sum >> 32;                      переносом становятся старшие 32 бита суммы

tmp.length = i + 1;                 обновляем длину результата на каждой итерации

в RSA сложение используется постоянно: при инкременте счетчиков, в алгоритме Евклида, при редукции Монгомери.
эта функция работает за O(max_len) и абсолютно надежна за счет 64-битного буфера.

Исправленно:
    раньше в цикле стояло условие i < max_len, что приводило к потере старшего бита при переполнении на последнем шаге.
    теперь добавлено условие || carry, что гарантирует выполнение еще одной итерации, если есть перенос.

    совпадение указателей. При вызове bigint(&result, &result, &number_B) функция bigint_init(result) стирала result до чтения.
    теперь сумма считаеться в tmp и копируеться в result в самом конце, что предотвращает потерю данных.

    выход за массив. Изза || carry, цикл мог записать в tmp.limbs[BIGINT_LIMBS], что приводило к переполнению.
    Добавлено условие i < BIGINT_LIMBS, чтобы предотвратить запись за пределы массива.
*/

void bigint_sub(bigint_t *result, const bigint_t *number_A, const bigint_t *number_B)
{
    bigint_t tmp;
    bigint_init(&tmp);
    int64_t borrow = 0;

    for (int i = 0; i < number_A->length; i++)
    {
        int64_t diff = (int64_t)number_A->limbs[i] - borrow;
        if (i < number_B->length)
            diff -= number_B->limbs[i];

        if (diff < 0)
        {
            diff += 0x100000000LL;
            borrow = 1;
        }
        else
        {
            borrow = 0;
        }
        tmp.limbs[i] = (uint32_t)diff;
    }

    tmp.length = number_A->length;

    while (tmp.length > 0 && tmp.limbs[tmp.length - 1] == 0)
    {
        tmp.length--;
    }

    bigint_copy(result, &tmp);
}
/*
функция вычитает число B из числа A (result = A - B)
работает по принципу вычитания в столбик с заемом (borrow)

важно: эта функция считает, что A >= B.
структура не поддерживает отрицательные числа, поэтому если A < B, результат будет мусором.
в RSA нужно смотреть за тем, чтобы вычитаемое не было больше уменьшаемого (например, при взятии по модулю).

int64_t borrow = 0;         нужно чтобы ловить отрицательные значения при переполнении вниз

for (int i = 0; i < number_A->length; i++)
    идем по длине числа А. так как А >= В, длина А всегда больше или равна длине В.

int64_t diff = (int64_t)number_A->limbs[i] - borrow;
if (i < number_B->length) diff -= number_B->limbs[i];
    берем слово из А, вычитаем заем с прошлого шага и вычитаем слово из В (если оно есть)

if (diff < 0) {
    diff += 0x100000000LL;
    borrow = 1;
}
    это эмуляция аппаратного флага заема (borrow flag) из ассемблера
    если результат отрицательный, значит, нам не хватило значения в этом разряде
    мы "занимаем" 1 у следующего старшего разряда
    в 32-битной арифметике "занять 1" означает прибавить 2^32 (то есть 0x100000000)

например: 5 - 10 = -5
    -5 + 4294967296 (0x100000000) = 4294967291, что в hex равно 0xFFFFFFFB
    именно это значение и должно быть записано в 32-битный лимб
    компилятор сам сделает это преобразование, потому что diff у нас int64_t

result->limbs[i] = (uint32_t)diff;
    записываем корректное 32-битное значение в результат.
    старшие биты просто отсекутся при приведении типа.

result->length = number_A->length;
    временно считаем, что длина результата равна длине А

while (result->length > 0 && result->limbs[result->length - 1] == 0) {
    result->length--;
}
    обрезка ведущих нулей (trimming) - критически важная часть

в RSA вычитание нужно для алгоритма Евклида (нахождение НОД), для модульного вычитания
и для проверки условий. правильная обрезка нулей в конце делает эту функцию безопасной для всех криптографических циклов.

-----------------------

bigint_sub уничтожает свои входные данные, если они равны нулю. Поэтому мы используем временную переменную tmp, чтобы сохранить результат и потом скопировать его в result.

"Здесь result и number_A указывают на одну и ту же переменную.
Первая строка функции, bigint_init(result), обнуляет rem ещё до того,
как он будет прочитан. number_A->length становится равным 0,
цикл не выполняется ни разу, и результат всегда равен нулю."

Решение:
    считать во временну переменную tmp, а в конце вызвать bigint_copy(result, &tmp);
*/

void bigint_mul(bigint_t *result, const bigint_t *number_A, const bigint_t *number_B)
{
    bigint_init(result);
    if (number_A->length == 0 || number_B->length == 0)
        return;

    uint32_t temp[BIGINT_LIMBS * 2] = {0}; // массив для результата (временный)

    for (int i = 0; i < number_A->length; i++)
    {
        uint64_t carry = 0;

        for (int j = 0; j < number_B->length; j++)
        {
            uint64_t prod = (uint64_t)number_A->limbs[i] * number_B->limbs[j] + temp[i + j] + carry;
            // a[i] * b[j] + temp[i+j] + carry

            temp[i + j] = (uint32_t)(prod & 0xFFFFFFFF);
            carry = prod >> 32;
        }

        temp[i + number_B->length] += (uint32_t)carry;
    }

    memcpy(result->limbs, temp, sizeof(result->limbs));

    int total = number_A->length + number_B->length;

    if (total > BIGINT_LIMBS)
    {
        total = BIGINT_LIMBS;
    }

    result->length = total;

    while (result->length > 0 && result->limbs[result->length - 1] == 0)
    {
        result->length--;
    }
}
/*
умножение в столбик

функция умножает два огромных числа используя алгорит в столбик

создаеться временный массив temp размером в два раза больше максимальной длины и инициализируеться нулями

внешний цикл перебирает все 32-х битные слова первого числа А
    внутренний цикл перебирает все слова второго числа B

после внтреннего цикла остаток переноса записываеться в следующию ячейку
ну и готовый массив копируеться в result
длинна устанавливаеться как сумма длин А и В затем цикл while сьедет ведущие нули чтобы длина числа была реальной
*/

void bigint_shl(bigint_t *number, int bits)
{
    if (number->length == 0 || bits == 0)
    {
        return;
    }

    int words = bits / 32;
    int shift = bits % 32;

    bigint_t tmp;
    bigint_init(&tmp);

    for (int i = 0; i < number->length && i + words < BIGINT_LIMBS; i++)
    {
        tmp.limbs[i + words] |= number->limbs[i] << shift;

        if (shift != 0 && i + words + 1 < BIGINT_LIMBS)
        {
            tmp.limbs[i + words + 1] |= number->limbs[i] >> (32 - shift);
        }
    }

    tmp.length = BIGINT_LIMBS;

    while (tmp.length > 0 && tmp.limbs[tmp.length - 1] == 0)
    {
        tmp.length--;
    }

    *number = tmp;
}
/*
функция сдвигает все биты числа влево (эквивалентно умножению на 2^bits)

Исправлена ошибка в предыдущей версии, где сдвиг влево мог перезаписать данные в том же массиве, что приводило к потере информации.
Теперь используется временная переменная tmp для хранения результата.

младшие слова не обнулялись. Сдвиг идет в пустой tmp поэтому внизу всегда остаються нули

выход на массив. обе записи проверяют границу BIGINT_LIMBS, чтобы не выйти за пределы массива.
сдвиг uint32_t на 32 бита в C являеться неопределенным поведением, поэтому перенос в соседнее слово выполняеться только при shift != 0

так же:
    Переполнение. Биты, не поместившиеся в 4096, в обеих функциях молча отбрасываются.
    Память не портится, но результат будет по модулю 2^4096.

    bigint_sub. Её тоже обязательно исправить (код в моём первом ответе), иначе RSA по-прежнему
    будет выдавать неверный результат. Не забудьте и про &pub->n в rsa_encrypt.
*/

void bigint_shr(bigint_t *number, int bits)
{
    if (number->length == 0 || bits == 0)
    {
        return;
    }

    int words = bits / 32;
    int shift = bits % 32;

    if (words >= number->length)
    {
        bigint_init(number);
        return;
    }

    for (int i = 0; i < number->length - words; i++)
    {
        number->limbs[i] = number->limbs[i + words];
    }
    number->length -= words;

    if (shift > 0)
    {
        for (int i = 0; i < number->length; i++)
        {
            number->limbs[i] >>= shift;
            if (i + 1 < number->length)
            {
                number->limbs[i] |= (number->limbs[i + 1] << (32 - shift));
            }
        }
    }
    while (number->length > 0 && number->limbs[number->length - 1] == 0)
    {
        number->length--;
    }
}
/*
сдвиг вправо
это обратная операция сдвигов вправо

если мы сдвигаем больше чем длина самого числа то все значащие биты улетят в без понятие куда - функция просто обнуляет число bigint_init

перезаписываем младшие слова старшими
слово i заменяеться слово i+words
это отбрасывает младшие куски числа

потом нужно сдвинуть каждый оставшийся кусочек вправо
    number->limbs[i] >>= shift; — сдвигаем слово вправо

    number->limbs[i] |= (number->limbs[i + 1] << (32 - shift)); — а те биты
    которые отрезались справа, нам не нужны, но нам нужны биты из следующего (более старшего) слова
    берём его младшие биты и приклеиваем к нашему слову через |=

ну и в итоге так же удаляються ведущие нули чтобы не таскать за собой пустые ячейки
*/

int bigint_get_bit(const bigint_t *number, int bits)
{
    int word = bits / 32;
    int position = bits % 32;

    if (word >= number->length)
    {
        return 0;
    }

    return (number->limbs[word] >> position) & 1;
}
/*
функция достает значение конкретного бита 0 или 1 из огромного числа по его порядкового номера

word = bits / 32
    так как число храниться в виде массива 32-х битных слов то нужно делить индекс нужного бита на 32
    и word как раз хранит в каком именно слове (ячейке массива) находиться этот байт

powition = bits % 32
    остаток от деления на 32 показвает на какой именно позиции этого слова находиться этот байт

if(word >= number->length){return 0;}
    проверка на выход за границы
    если просить бит который находиться дальше чем реальная длинна числа - значит запрашиваем старший бит
    по умолчанию всегда ноль

return (number->limbs[word] >> position) & 1;
    берем нужное слово из памяти
    сдвигаем вправо на position раз
    делаем побитовое и (& 1) чтобы оставить только правый бит и все остальное стереть в ноль
    возвращаем в результат

в RSA в алгоритме возведени в степерь по модулю нужно перебиьрать биты показателя стапени от младшего к старшему
эта функция позволяет узнать равна ли текущая позиция еденице или нулю
*/

void bigint_print_hex(const bigint_t *number)
{
    if (number->length == 0)
    {
        printf("0\n");

        return;
    }

    printf("0x%X", number->limbs[number->length - 1]);

    for (int i = number->length - 2; i >= 0; i--)
    {
        printf("%08X", number->limbs[i]);
    }

    printf("\n");
}
/*
эта функция выводит огромное число bigint на экран в шестнадцатеричном формате
и она нужна для отладки чтобы можно было увидеть глазами и проверить что математические операции типа сложения или умножения работают правильно

if(number->length == 0)                                 если число равно нулю то просто надо напечатать 0
printf("0x%X", number->limbs[number->length - 1]);      печать самого старшего слова (берем самое последнее слово и печатаем его без ведущих нулей)
for(...)                                                печать остальных слов (в обратном порядке)
*/

void bigint_from_bytes(bigint_t *number, const uint8_t *bytes, size_t len)
{
    bigint_init(number);

    for (size_t i = 0; i < len; i++)
    {
        bigint_shl(number, 8);
        number->limbs[0] |= (uint32_t)bytes[i];

        if (number->length == 0 && bytes[i] != 0)
        {
            number->length = 1;
        }
    }
}

int bigint_to_bytes(const bigint_t *number, uint8_t *out, size_t out_len)
{
    size_t bits = (size_t)number->length * 32;

    while (bits > 0 && !bigint_get_bit(number, (int)bits - 1))
    {
        bits--;
    }

    if (bits > out_len * 8)
    {
        return 0; // число не помещается в буфер
    }

    memset(out, 0, out_len);

    for (size_t byte = 0; byte < out_len; byte++)
    {
        size_t bitpos = byte * 8;
        size_t w = bitpos / 32;
        int s = (int)(bitpos % 32);

        uint32_t v = 0;

        if (w < (size_t)number->length)
        {
            v = number->limbs[w] >> s;

            if (s > 24 && w + 1 < (size_t)number->length)
            {
                v |= number->limbs[w + 1] << (32 - s);
            }
        }

        out[out_len - 1 - byte] = (uint8_t)(v & 0xFF);
    }

    return 1;
}

int bigint_from_hex(bigint_t *number, const char *hex)
{
    bigint_init(number);

    if (hex[0] == '0' && (hex[1] == 'x' || hex[1] == 'X'))
    {
        hex += 2;
    }

    size_t len = strlen(hex);

    for (size_t i = 0; i < len; i++)
    {
        char c = hex[i];
        uint8_t nib;

        if (c >= '0' && c <= '9') nib = (uint8_t)(c - '0');
        else if (c >= 'a' && c <= 'f') nib = (uint8_t)(c - 'a' + 10);
        else if (c >= 'A' && c <= 'F') nib = (uint8_t)(c - 'A' + 10);
        else return 0;

        bigint_shl(number, 4);
        number->limbs[0] |= nib;

        if (number->length == 0 && nib != 0)
        {
            number->length = 1;
        }
    }

    return 1;
}

void bigint_divmod(bigint_t *quot, bigint_t *rem,
                   const bigint_t *A, const bigint_t *B)
{
    bigint_init(quot);
    bigint_init(rem);

    if (bigint_is_zero(B))
    {
        return;
    }

    bigint_t r;
    bigint_init(&r);

    int bit_len_A = A->length * 32;

    while (bit_len_A > 0 && !bigint_get_bit(A, bit_len_A - 1))
    {
        bit_len_A--;
    }

    for (int i = bit_len_A - 1; i >= 0; i--)
    {
        bigint_shl(&r, 1);

        if (bigint_get_bit(A, i))
        {
            r.limbs[0] |= 1;
            if (r.length == 0) r.length = 1;
        }

        if (bigint_cmp(&r, B) >= 0)
        {
            bigint_sub(&r, &r, B);

            int w = i / 32;
            int b = i % 32;

            if (w < BIGINT_LIMBS)
            {
                quot->limbs[w] |= (1u << b);
                if (w + 1 > quot->length) quot->length = w + 1;
            }
        }
    }

    bigint_copy(rem, &r);

    while (quot->length > 0 && quot->limbs[quot->length - 1] == 0)
    {
        quot->length--;
    }
}

int bigint_mod_inv(bigint_t *result, const bigint_t *a, const bigint_t *m)
{
    bigint_t t, newt, r, newr, q, rem, prod, tmp;

    bigint_init(&t);              // t = 0
    bigint_from_int(&newt, 1);    // newt = 1
    bigint_copy(&r, m);           // r = m
    bigint_mod(&newr, a, m);      // newr = a mod m

    if (bigint_is_zero(&newr))
    {
        return 0;
    }

    while (!bigint_is_zero(&newr))
    {
        bigint_divmod(&q, &rem, &r, &newr); // q = r / newr, rem = r % newr

        // prod = (q * newt) mod m
        bigint_mul(&prod, &q, &newt);
        bigint_mod(&prod, &prod, m);

        // tmp = (t - prod) mod m
        if (bigint_cmp(&t, &prod) >= 0)
        {
            bigint_sub(&tmp, &t, &prod);
        }
        else
        {
            bigint_add(&tmp, &t, m);
            bigint_sub(&tmp, &tmp, &prod);
        }

        // (t, newt) = (newt, tmp); (r, newr) = (newr, rem)
        bigint_copy(&t, &newt);
        bigint_copy(&newt, &tmp);
        bigint_copy(&r, &newr);
        bigint_copy(&newr, &rem);
    }

    bigint_t one;
    bigint_from_int(&one, 1);

    if (bigint_cmp(&r, &one) != 0)
    {
        return 0; // НОД != 1 — обратного элемента нет
    }

    bigint_copy(result, &t);
    return 1;
}