/* serverTCP_nomegruppo.c */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef WIN32
    #include <winsock2.h>
    typedef int socklen_t;      // Windows non ha socklen_t
#else
    #include <sys/socket.h>
    #include <arpa/inet.h>
    #include <unistd.h>
    #define closesocket close   // Solo su Linux/macOS
#endif

#define PORT 48000
#define BUFSIZE 256

void error_handler(const char *msg) {
    perror(msg);
    exit(EXIT_FAILURE);
}

int main(void) {
#ifdef WIN32
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2,2), &wsaData) != 0) {
        printf("WSAStartup failed\n");
        return EXIT_FAILURE;
    }
#endif

    int server_sock, client_sock;
    struct sockaddr_in server_addr, client_addr;
    socklen_t client_len = sizeof(client_addr);
    char buffer[BUFSIZE];
    int n1, n2, n3, res;

    /* 1. Creazione socket */
    server_sock = socket(PF_INET, SOCK_STREAM, 0);
    if (server_sock < 0) error_handler("socket() failed");

    /* 2. Bind */
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;  /* accetta da qualsiasi interfaccia */
    server_addr.sin_port = htons(PORT);

    if (bind(server_sock, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0)
        error_handler("bind() failed");

    /* 3. Listen */
    if (listen(server_sock, 5) < 0)
        error_handler("listen() failed");

    printf("Server in ascolto sulla porta %d...\n", PORT);

    /* 11. Il server resta sempre in ascolto: loop esterno */
    while (1) {
        /* 4. Accept: bloccante fino alla connessione */
        client_sock = accept(server_sock, (struct sockaddr *)&client_addr, &client_len);
        if (client_sock < 0) {
            error_handler("accept() failed");
        }

        printf("Client connesso da %s:%d\n",
               inet_ntoa(client_addr.sin_addr),
               ntohs(client_addr.sin_port));

        /* 5. Invia "connessione avvenuta" */
        const char *msg_conn = "connessione avvenuta";
        send(client_sock, msg_conn, strlen(msg_conn), 0);

        /* Ciclo di ricezione numeri finché il client è connesso */
        while (1) {
            memset(buffer, 0, BUFSIZE);
            int bytes = recv(client_sock, buffer, BUFSIZE - 1, 0);
            if (bytes <= 0) {
                /* Client disconnesso */
                printf("Client disconnesso.\n");
                break;
            }
            buffer[bytes] = '\0';

            /* 8. Riceve i tre interi */
            if (sscanf(buffer, "%d %d %d", &n1, &n2, &n3) != 3) {
                printf("Formato non valido ricevuto: %s\n", buffer);
                continue;
            }

            res = n1 + n2 - n3;
            printf("la somma di %d+%d-%d=%d\n", n1, n2, n3, res);

            /* 9. Se res=100 invia QUIT, altrimenti il risultato */
            if (res == 100) {
                const char *quit = "QUIT";
                send(client_sock, quit, strlen(quit), 0);
                printf("Inviato QUIT al client.\n");
            } else {
                char res_str[32];
                sprintf(res_str, "%d", res);
                send(client_sock, res_str, strlen(res_str), 0);
            }
        }

        closesocket(client_sock);
    }

    closesocket(server_sock);
#ifdef WIN32
    WSACleanup();
#endif
    return 0;
}