#if defined WIN32
#include <winsock.h>
typedef int socklen_t;
#else
#define closesocket close
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <unistd.h>
#endif
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define ECHOMAX 255

void ErrorHandler(const char *errorMessage) {
    printf("%s\n", errorMessage);
}

void ClearWinSock() {
#if defined WIN32
    WSACleanup();
#endif
}

static int isVowel(char c) {
    c = (char)tolower((unsigned char)c);
    return c == 'a' || c == 'e' || c == 'i' || c == 'o' || c == 'u';
}

int main(void) {
#if defined WIN32
    WSADATA wsaData;
    int iResult = WSAStartup(MAKEWORD(2, 2), &wsaData);
    if (iResult != 0) {
        printf("error at WSAStartup\n");
        return EXIT_FAILURE;
    }
#endif

    int sock;
    struct sockaddr_in servAddr;
    struct sockaddr_in fromAddr;
    socklen_t fromSize;
    struct hostent *host;
    char hostName[ECHOMAX + 1];
    char text[ECHOMAX + 1];
    char buffer[ECHOMAX + 1];
    int port, respLen, i, count = 0;
    const char *hello = "Ciao";

    printf("Inserisci il nome dell'host del server: ");
    if (scanf("%255s", hostName) != 1) return EXIT_FAILURE;
    printf("Inserisci la porta del server: ");
    if (scanf("%d", &port) != 1) return EXIT_FAILURE;

    host = gethostbyname(hostName);
    if (host == NULL) {
        ErrorHandler("gethostbyname() failed: host sconosciuto");
        ClearWinSock();
        return EXIT_FAILURE;
    }

    memset(&servAddr, 0, sizeof(servAddr));
    servAddr.sin_family = AF_INET;
    servAddr.sin_port = htons((unsigned short)port);
    memcpy(&servAddr.sin_addr, host->h_addr_list[0], host->h_length);

    if ((sock = socket(PF_INET, SOCK_DGRAM, IPPROTO_UDP)) < 0) {
        ErrorHandler("socket() failed");
        ClearWinSock();
        return EXIT_FAILURE;
    }

    if (sendto(sock, hello, (int)strlen(hello), 0, (struct sockaddr *)&servAddr,
               sizeof(servAddr)) != (int)strlen(hello)) {
        ErrorHandler("sendto() sent different number of bytes than expected");
        closesocket(sock);
        ClearWinSock();
        return EXIT_FAILURE;
    }

    fromSize = sizeof(fromAddr);
    respLen = recvfrom(sock, buffer, ECHOMAX, 0, (struct sockaddr *)&fromAddr, &fromSize);
    if (respLen < 0) {
        ErrorHandler("recvfrom() failed");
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
    buffer[respLen] = '\0';
    printf("Ricevuto: %s\n", buffer);

    printf("Inserisci una stringa alfanumerica: ");
    if (scanf("%255s", text) != 1) {
        closesocket(sock);
        ClearWinSock();
        return EXIT_FAILURE;
    }
    for (i = 0; text[i] != '\0'; i++)
        if (isVowel(text[i])) count++;
    printf("Vocali trovate: %d\n", count);

    for (i = 0; text[i] != '\0'; i++) {
        if (!isVowel(text[i])) continue;

        if (sendto(sock, &text[i], 1, 0, (struct sockaddr *)&servAddr,
                   sizeof(servAddr)) != 1) {
            ErrorHandler("sendto() sent different number of bytes than expected");
            continue;
        }

        fromSize = sizeof(fromAddr);
        respLen = recvfrom(sock, buffer, ECHOMAX, 0, (struct sockaddr *)&fromAddr, &fromSize);
        if (respLen < 0) {
            ErrorHandler("recvfrom() failed");
            continue;
        }
        buffer[respLen] = '\0';
        printf("Vocale maiuscola ricevuta: %s\n", buffer);
    }

    closesocket(sock);
    ClearWinSock();
    return EXIT_SUCCESS;
}
