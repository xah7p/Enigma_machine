#include <arpa/inet.h>
#include <netinet/in.h>
#include <stdio.h>
#include <sys/socket.h>
#include <unistd.h>

#define PORT 8083
#define ALPHABET 26

uint8_t reflector_map[ALPHABET] = {24, 17, 20, 7, 16, 18, 11, 3, 15, 23, 13, 6, 14,
                                   10, 12, 8,  4, 1,  5,  25, 2, 22, 21, 9,  0, 19};

int main()
{
    int sock = socket(AF_INET, SOCK_STREAM, 0);
    struct sockaddr_in addr = {0};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(PORT);
    addr.sin_addr.s_addr = inet_addr("127.0.0.1");

    int opt = 1;
    setsockopt(sock, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
    bind(sock, (struct sockaddr *)&addr, sizeof(addr));
    listen(sock, 1);
    printf("Reflector порт %d\n", PORT);

    while (1)
    {
        int client = accept(sock, NULL, NULL);
        printf("Р2 подключён\n");

        uint8_t input_signal;
        while (recv(client, &input_signal, 1, 0) > 0)
        {
            if (input_signal < ALPHABET)
            {
                printf("%c → %c\n", 'A' + input_signal, 'A' + reflector_map[input_signal]);
                send(client, &reflector_map[input_signal], 1, 0);
            }
        }
        close(client);
    }
}
