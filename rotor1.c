#include <arpa/inet.h>
#include <netinet/in.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

#define LISTEN_PORT 8081
#define NEXT_PORT 8082
#define ALPHABET 26

typedef enum
{
    FORWARD,
    BACKWARD
} direction_e;

uint8_t forward[ALPHABET] = {4,  10, 12, 5,  11, 6,  3,  16, 21, 25, 13, 19, 14,
                             22, 24, 7,  23, 20, 18, 15, 0,  8,  1,  17, 2,  9};
uint8_t backward[ALPHABET];
uint8_t position = 0;
uint8_t letter_count = 0; 

static void init_backward(void);
static uint8_t apply_rotor(uint8_t in, direction_e dir);
static void check_advance(void);

int main()
{
    init_backward();

    int next_sock = socket(AF_INET, SOCK_STREAM, 0);
    struct sockaddr_in next_addr = {0};
    next_addr.sin_family = AF_INET;
    next_addr.sin_port = htons(NEXT_PORT);
    next_addr.sin_addr.s_addr = inet_addr("172.20.10.2");
    connect(next_sock, (struct sockaddr *)&next_addr, sizeof(next_addr));
    printf("Подключен к диску 2\n");

    int client_sock = socket(AF_INET, SOCK_STREAM, 0);
    struct sockaddr_in client_addr = {0};
    client_addr.sin_family = AF_INET;
    client_addr.sin_port = htons(LISTEN_PORT);
    client_addr.sin_addr.s_addr = inet_addr("0.0.0.0");
    bind(client_sock, (struct sockaddr *)&client_addr, sizeof(client_addr));
    listen(client_sock, 1);

    int from_client = accept(client_sock, NULL, NULL);
    printf("Ротор%d подключён к клиенту, accept: %d\n", LISTEN_PORT - 8080, from_client);

    while (1)
    {
        uint8_t command, value = 0;
        int res = recv(from_client, &command, 1, 0);
        printf("получена команда: %c, recv: %d\n", (char) ('A' + command), res);
        if (command == 'R')
        {
            recv(from_client, &value, 1, 0);
            printf("получен поворот: %u\n", value);
            position = value % ALPHABET;

            uint8_t next_pos;
            recv(from_client, &next_pos, 1, 0);
            printf("получен поворот второго диска: %u\n", next_pos);
            send(next_sock, &command, 1, 0);
            printf("отправлена команда: %c\n", (char) ('A' + command));
            send(next_sock, &next_pos, 1, 0);
            printf("отправлен поворот второму диску: %u\n", next_pos);

            uint8_t ok;
            recv(next_sock, &ok, 1, 0);
            printf("получен ответ второго диска: %s", ok ? "OK\n": "FAILED\n");
            send(from_client, &ok, 1, 0);
            printf("отправлен ответ клиенту: %s", ok ? "OK\n": "FAILED\n");
        }
        else if (command == 'E')
        { 
            recv(from_client, &value, 1, 0);
            printf("получена буква: %c\n", (char) ('A' + value));

            check_advance(); 

            uint8_t signal = apply_rotor(value, FORWARD);
            send(next_sock, &command, 1, 0);
            printf("отправлена команда: %c\n", (char) ('A' + command));
            send(next_sock, &signal, 1, 0);
            printf("отправлена буква: %c\n", (char) ('A' + signal));

            recv(next_sock, &signal, 1, 0);
            printf("получена буква: %c\n", (char) ('A' + signal));
            signal = apply_rotor(signal, BACKWARD);
            send(from_client, &signal, 1, 0);
            printf("отправлена буква: %c\n", (char) ('A' + signal));

            letter_count++; 
        }
        else 
            printf("неизвестная команда");
    }
}

static void init_backward(void)
{
    for (int i = 0; i < ALPHABET; i++)
        backward[forward[i]] = i;
}

static void check_advance(void)
{
    if (letter_count % ALPHABET == 25)
    {
        position = (position + 1) % ALPHABET;
        printf("Ротор%d повернулся! pos=%d\n", LISTEN_PORT - 8080, position);
    }
}

static uint8_t apply_rotor(uint8_t in, direction_e dir)
{
    in = (in + position) % ALPHABET;
    in = (dir == FORWARD) ? forward[in] : backward[in];
    in = (in + ALPHABET - position) % ALPHABET;
    return in;
}
