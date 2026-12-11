/* serverUDP_G36.c */

#if defined WIN32
#include <winsock.h>
#else
#define closesocket close
#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <netdb.h>
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define ECHOMAX 255
#define PORT 48000

void ErrorHandler(char *errorMessage) {
    printf("%s\n", errorMessage);
}

void ClearWinSock() {
#if defined WIN32
    WSACleanup();
#endif
}

int isVowel(char c) {
    char lower = (char)tolower((unsigned char)c);
    return (lower == 'a' || lower == 'e' || lower == 'i' || lower == 'o' || lower == 'u');
}

int main(void) {
#if defined WIN32
    WSADATA wsaData;
    int iResult = WSAStartup(MAKEWORD(2, 2), &wsaData);
    if (iResult != 0) {
        printf("Error at WSAStartup\n");
        return EXIT_FAILURE;
    }
#endif

    int sock;
    struct sockaddr_in servAddr;
    struct sockaddr_in clntAddr;
    unsigned int cliAddrLen;
    char buffer[ECHOMAX];
    int recvMsgSize;
    struct hostent *clientHost;
    char *clientHostname;

    // CREAZIONE DELLA SOCKET UDP
    if ((sock = socket(PF_INET, SOCK_DGRAM, IPPROTO_UDP)) < 0) {
        ErrorHandler("socket() failed");
        ClearWinSock();
        return EXIT_FAILURE;
    }

    // COSTRUZIONE DELL'INDIRIZZO DEL SERVER
    memset(&servAddr, 0, sizeof(servAddr));
    servAddr.sin_family = AF_INET;
    servAddr.sin_port = htons(PORT);
    servAddr.sin_addr.s_addr = htonl(INADDR_ANY); // Accetta connessioni su qualsiasi interfaccia locale

    // BIND DELLA SOCKET
    if (bind(sock, (struct sockaddr *)&servAddr, sizeof(servAddr)) < 0) {
        ErrorHandler("bind() failed");
        closesocket(sock);
        ClearWinSock();
        return EXIT_FAILURE;
    }

    printf("Server UDP in ascolto sulla porta %d...\n", PORT);

    // CICLO INFINITO DI ASCOLTO 
    while (1) {
        // FASE 1: Ricezione messaggio iniziale dal client
        cliAddrLen = sizeof(clntAddr);
        memset(buffer, 0, ECHOMAX);

        recvMsgSize = recvfrom(sock, buffer, ECHOMAX - 1, 0, (struct sockaddr *)&clntAddr, &cliAddrLen);
        if (recvMsgSize < 0) {
            ErrorHandler("recvfrom() failed");
            continue;
        }
        buffer[recvMsgSize] = '\0';

        // Risoluzione inversa DNS per ottenere il nome host del client
        clientHost = gethostbyaddr((char *)&clntAddr.sin_addr, sizeof(clntAddr.sin_addr), AF_INET);
        if (clientHost != NULL && clientHost->h_name != NULL) {
            clientHostname = clientHost->h_name;
        } else {
            clientHostname = inet_ntoa(clntAddr.sin_addr);
        }

        printf("MSG ricevuto dal client con nomehost: %s -> \"%s\"\n", clientHostname, buffer);

        // Invio stringa "OK" al client 
        const char *okMsg = "OK";
        int okLen = (int)strlen(okMsg);
        if (sendto(sock, okMsg, okLen, 0, (struct sockaddr *)&clntAddr, sizeof(clntAddr)) != okLen) {
            ErrorHandler("sendto() OK failed");
            continue;
        }

        // Ricezione stringhe alfanumeriche e conversione vocali 
        while (1) {
            cliAddrLen = sizeof(clntAddr);
            memset(buffer, 0, ECHOMAX);

            recvMsgSize = recvfrom(sock, buffer, ECHOMAX - 1, 0, (struct sockaddr *)&clntAddr, &cliAddrLen);
            if (recvMsgSize < 0) {
                ErrorHandler("recvfrom() string failed");
                break;
            }
            buffer[recvMsgSize] = '\0';

            // Se il client invia stringa vuota per segnalare terminazione sessione
            if (recvMsgSize == 0 || strlen(buffer) == 0) {
                printf("Client %s ha terminato l'invio.\n\n", clientHostname);
                break;
            }

            // Conversione in MAIUSCOLO di ogni vocale presente nella stringa ricevuta
            for (int i = 0; i < recvMsgSize; i++) {
                if (isVowel(buffer[i])) {
                    buffer[i] = (char)toupper((unsigned char)buffer[i]);
                }
            }

            // Invio della stringa manipolata allo stesso client
            if (sendto(sock, buffer, recvMsgSize, 0, (struct sockaddr *)&clntAddr, sizeof(clntAddr)) != recvMsgSize) {
                ErrorHandler("sendto() manipulated string failed");
                break;
            }
        }
    }

    closesocket(sock);
    ClearWinSock();
    return EXIT_SUCCESS;
}