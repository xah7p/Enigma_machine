#include <arpa/inet.h>
#include <netinet/in.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

#define LISTEN_PORT 8082
#define MIRROR_PORT 8083
#define ALPHABET 26

typedef enum
{
    FORWARD,
    BACKWARD
} direction_e;

uint8_t forward[ALPHABET] = { 19, 3, 18, 24, 17, 1, 0, 15, 6, 25, 2, 12, 16, 5, 11, 23, 8, 20, 14, 10, 13, 7, 4, 22, 9, 21 };
uint8_t backward[ALPHABET];
uint8_t position = 0;
uint8_t letter_count = 0;

static void init_backward(void);
static uint8_t apply_rotor(uint8_t in, direction_e dir);
static void check_advance(void);

int main()
{
    init_backward();
    int mirror_sock = socket(AF_INET, SOCK_STREAM, 0);
    struct sockaddr_in mirror_addr = { 0 };
    mirror_addr.sin_family = AF_INET;
    mirror_addr.sin_port = htons(MIRROR_PORT);
    mirror_addr.sin_addr.s_addr = inet_addr("172.20.10.8");
    connect(mirror_sock, (struct sockaddr *)&mirror_addr, sizeof(mirror_addr));

    int rotor1_sock = socket(AF_INET, SOCK_STREAM, 0);
    struct sockaddr_in rotor1_addr = { 0 };
    rotor1_addr.sin_family = AF_INET;
    rotor1_addr.sin_port = htons(LISTEN_PORT);
    rotor1_addr.sin_addr.s_addr = inet_addr("0.0.0.0");
    bind(rotor1_sock, (struct sockaddr *)&rotor1_addr, sizeof(rotor1_addr));
    listen(rotor1_sock, 1);

    int from_rotor1 = accept(rotor1_sock, NULL, NULL);
    printf("Р2 подключён к Р1 и зеркалу\n");

    while (1)
    {
        uint8_t command;
        recv(from_rotor1, &command, 1, 0);
        printf("Получена команда : %c", (char)('A' + command));

        if (command == 'R')
        {
            uint8_t value;
            recv(from_rotor1, &value, 1, 0);
            printf("Получено: %u\n", value);
            position = value % ALPHABET;

            uint8_t ok = 1;
            send(from_rotor1, &ok, 1, 0);
        }
        else if (command == 'E')
        {
            uint8_t value;
            recv(from_rotor1, &value, 1, 0);
            printf("Получено: %c\n", (char)('A' + value));

            check_advance();

            uint8_t signal = apply_rotor(value, FORWARD);
            send(mirror_sock, &signal, 1, 0);
            printf("Отправлено: %c\n", (char)('A' + signal));
            recv(mirror_sock, &signal, 1, 0);
            printf("Получено: %c\n", (char)('A' + signal));
            signal = apply_rotor(signal, BACKWARD);
            send(from_rotor1, &signal, 1, 0);
            printf("Отправлено: %c\n", (char)('A' + signal));
            letter_count++;
        }
    }
    return 0;
}

static void init_backward(void)
{
    for (int i = 0; i < ALPHABET; i++)
        backward[forward[i]] = i;
}

static void check_advance(void)
{
    position = (position + 1) % ALPHABET;
}

static uint8_t apply_rotor(uint8_t in, direction_e dir)
{
    in = (in + position) % ALPHABET;
    in = (dir == FORWARD) ? forward[in] : backward[in];
    in = (in + ALPHABET - position) % ALPHABET;
    return in;
}
