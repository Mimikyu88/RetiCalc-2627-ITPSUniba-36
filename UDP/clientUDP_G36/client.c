/* clientUDP_G36.c */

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

void ErrorHandler(char *errorMessage) {
    printf("%s\n", errorMessage);
}

void ClearWinSock() {
#if defined WIN32
    WSACleanup();
#endif
}

int isUpperVowel(char c) {
    return (c == 'A' || c == 'E' || c == 'I' || c == 'O' || c == 'U');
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
    struct sockaddr_in fromAddr;
    unsigned int fromSize;
    struct hostent *host;

    char hostName[ECHOMAX];
    int port;
    char inputBuffer[ECHOMAX];
    char recvBuffer[ECHOMAX];
    int sendLen, respLen;

    // Lettura da tastiera del nome dell'host e del numero di porta del Server
    printf("Inserisci il nome dell'host del server (es. localhost): ");
    if (fgets(hostName, sizeof(hostName), stdin) == NULL) {
        ErrorHandler("Errore nella lettura dell'host");
        ClearWinSock();
        return EXIT_FAILURE;
    }
    hostName[strcspn(hostName, "\r\n")] = '\0';

    printf("Inserisci il numero di porta del server (es. 48000): ");
    if (scanf("%d", &port) != 1) {
        ErrorHandler("Numero di porta non valido");
        ClearWinSock();
        return EXIT_FAILURE;
    }
    // Pulizia del buffer di input dopo scanf
    int ch;
    while ((ch = getchar()) != '\n' && ch != EOF);

    // Risoluzione DNS del nome host
    host = gethostbyname(hostName);
    if (host == NULL) {
        ErrorHandler("gethostbyname() failed: impossibile risolvere l'host");
        ClearWinSock();
        return EXIT_FAILURE;
    }

    // CREAZIONE DELLA SOCKET UDP
    if ((sock = socket(PF_INET, SOCK_DGRAM, IPPROTO_UDP)) < 0) {
        ErrorHandler("socket() failed");
        ClearWinSock();
        return EXIT_FAILURE;
    }

    // COSTRUZIONE DELL'INDIRIZZO DEL SERVER
    memset(&servAddr, 0, sizeof(servAddr));
    servAddr.sin_family = AF_INET;
    servAddr.sin_port = htons((unsigned short)port);
    memcpy(&servAddr.sin_addr, host->h_addr, host->h_length);

    // Invio messaggio iniziale a piacere al server 
    const char *initMsg = "Hello Server";
    sendLen = (int)strlen(initMsg);
    if (sendto(sock, initMsg, sendLen, 0, (struct sockaddr *)&servAddr, sizeof(servAddr)) != sendLen) {
        ErrorHandler("sendto() messaggio iniziale fallita");
        closesocket(sock);
        ClearWinSock();
        return EXIT_FAILURE;
    }

    // Ricezione stringa "OK" dal server e visualizzazione 
    fromSize = sizeof(fromAddr);
    memset(recvBuffer, 0, ECHOMAX);
    respLen = recvfrom(sock, recvBuffer, ECHOMAX - 1, 0, (struct sockaddr *)&fromAddr, &fromSize);
    if (respLen < 0) {
        ErrorHandler("recvfrom() OK fallita");
        closesocket(sock);
        ClearWinSock();
        return EXIT_FAILURE;
    }
    if (servAddr.sin_addr.s_addr != fromAddr.sin_addr.s_addr) {
        fprintf(stderr, "Error: received a packet from unknown source.\n");
        closesocket(sock);
        ClearWinSock();
        return EXIT_FAILURE;
    }
    recvBuffer[respLen] = '\0';
    printf("Risposta dal server: %s\n", recvBuffer);

    // Ciclo invio stringhe alfanumeriche fino a stringa vuota
    while (1) {
        printf("\nInserisci una stringa alfanumerica (stringa vuota per terminare): ");
        if (fgets(inputBuffer, sizeof(inputBuffer), stdin) == NULL) {
            break;
        }
        // Rimuove \r e \n
        inputBuffer[strcspn(inputBuffer, "\r\n")] = '\0';
        sendLen = (int)strlen(inputBuffer);

        // Se stringa vuota, invia datagramma vuoto al server per sbloccarlo e termina 
        if (sendLen == 0) {
            sendto(sock, "", 0, 0, (struct sockaddr *)&servAddr, sizeof(servAddr));
            printf("Stringa vuota inserita. Chiusura client...\n");
            break;
        }

        // Invio della stringa al server
        if (sendto(sock, inputBuffer, sendLen, 0, (struct sockaddr *)&servAddr, sizeof(servAddr)) != sendLen) {
            ErrorHandler("sendto() sent different number of bytes than expected");
            break;
        }

        // Ricezione della stringa manipolata dal server
        fromSize = sizeof(fromAddr);
        memset(recvBuffer, 0, ECHOMAX);
        respLen = recvfrom(sock, recvBuffer, ECHOMAX - 1, 0, (struct sockaddr *)&fromAddr, &fromSize);
        if (respLen < 0) {
            ErrorHandler("recvfrom() fallita");
            break;
        }
        if (servAddr.sin_addr.s_addr != fromAddr.sin_addr.s_addr) {
            fprintf(stderr, "Error: received a packet from unknown source.\n");
            break;
        }
        recvBuffer[respLen] = '\0';

        // Visualizza sullo std output ogni vocale maiuscola ricevuta dal server
        printf("Vocali maiuscole ricevute dal server: ");
        for (int i = 0; i < respLen; i++) {
            if (isUpperVowel(recvBuffer[i])) {
                printf("%c ", recvBuffer[i]);
            }
        }
        printf("\n");
    }

    closesocket(sock);
    ClearWinSock();
#if defined WIN32
    system("pause");
#endif
    return EXIT_SUCCESS;
}