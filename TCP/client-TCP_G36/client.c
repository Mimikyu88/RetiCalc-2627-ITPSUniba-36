/* clientTCP_nomegruppo.c */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef WIN32
    #include <winsock2.h>
    // Su Windows closesocket esiste già in winsock2.h: nessuna macro necessaria
#else
    #include <sys/socket.h>
    #include <arpa/inet.h>
    #include <unistd.h>
    #define closesocket close   // Solo su Linux/macOS: closesocket -> close
#endif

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

    int sock;
    struct sockaddr_in server_addr;
    char buffer[BUFSIZE];
    char ip_input[64];
    int port;

    /* 2. Legge IP e porta da tastiera */
    printf("Inserisci IP del server: ");
    scanf("%63s", ip_input);
    printf("Inserisci porta del server: ");
    scanf("%d", &port);

    /* 3. Creazione socket e connessione */
    sock = socket(PF_INET, SOCK_STREAM, 0);
    if (sock < 0) error_handler("socket() failed");

    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(port);
    server_addr.sin_addr.s_addr = inet_addr(ip_input);
    if (server_addr.sin_addr.s_addr == INADDR_NONE) {
        fprintf(stderr, "Indirizzo IP non valido\n");
        exit(EXIT_FAILURE);
    }

    if (connect(sock, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0)
        error_handler("connect() failed");

    /* 4. Visualizza IP dell'host con cui ha stabilito la connessione */
    printf("connesso con il client il cui nome IP: %s\n", ip_input);

    /* 6. Riceve e stampa "connessione avvenuta" */
    memset(buffer, 0, BUFSIZE);
    int bytes = recv(sock, buffer, BUFSIZE - 1, 0);
    if (bytes > 0) {
        buffer[bytes] = '\0';
        printf("Messaggio dal server: %s\n", buffer);
    }

    /* Ciclo principale */
    while (1) {
        int n1, n2, n3;
        /* 7. Legge tre interi da stdin */
        printf("Inserisci tre interi (n1 n2 n3): ");
        if (scanf("%d %d %d", &n1, &n2, &n3) != 3) {
            printf("Input non valido. Riprova.\n");
            /* Pulisce il buffer di input */
            int c;
            while ((c = getchar()) != '\n' && c != EOF);
            continue;
        }

        /* Invia i tre numeri come stringa */
        char send_buf[BUFSIZE];
        sprintf(send_buf, "%d %d %d", n1, n2, n3);
        send(sock, send_buf, strlen(send_buf), 0);

        /* 10. Riceve risposta dal server */
        memset(buffer, 0, BUFSIZE);
        bytes = recv(sock, buffer, BUFSIZE - 1, 0);
        if (bytes <= 0) {
            printf("Server disconnesso.\n");
            break;
        }
        buffer[bytes] = '\0';

        /* Se è QUIT chiude e termina */
        if (strcmp(buffer, "QUIT") == 0) {
            printf("Ricevuto QUIT. Chiusura connessione.\n");
            break;
        } else {
            /* Altrimenti stampa il risultato e torna al passo 7 */
            printf("Risultato ricevuto dal server: %s\n", buffer);
        }
    }

    closesocket(sock);
#ifdef WIN32
    WSACleanup();
#endif
    return 0;
}

