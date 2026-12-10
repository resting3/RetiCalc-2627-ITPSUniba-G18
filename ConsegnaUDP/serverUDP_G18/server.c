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
#define DEFAULT_PORT 48000

void ErrorHandler(const char *errorMessage) {
    printf("%s\n", errorMessage);
}

void ClearWinSock() {
#if defined WIN32
    WSACleanup();
#endif
}

int main(int argc, char *argv[]) {
    int port = DEFAULT_PORT;
    if (argc > 1)
        port = atoi(argv[1]);

#if defined WIN32
    WSADATA wsaData;
    int iResult = WSAStartup(MAKEWORD(2, 2), &wsaData);
    if (iResult != 0) {
        printf("error at WSAStartup\n");
        return EXIT_FAILURE;
    }
#endif

    int sock;
    struct sockaddr_in echoServAddr;
    struct sockaddr_in echoClntAddr;
    socklen_t cliAddrLen;
    char buffer[ECHOMAX + 1];
    int recvMsgSize;

    if ((sock = socket(PF_INET, SOCK_DGRAM, IPPROTO_UDP)) < 0) {
        ErrorHandler("socket() failed");
        ClearWinSock();
        return EXIT_FAILURE;
    }

    memset(&echoServAddr, 0, sizeof(echoServAddr));
    echoServAddr.sin_family = AF_INET;
    echoServAddr.sin_port = htons((unsigned short)port);
    echoServAddr.sin_addr.s_addr = htonl(INADDR_ANY);

    if (bind(sock, (struct sockaddr *)&echoServAddr, sizeof(echoServAddr)) < 0) {
        ErrorHandler("bind() failed");
        closesocket(sock);
        ClearWinSock();
        return EXIT_FAILURE;
    }

    printf("Server in ascolto sulla porta %d...\n", port);

    while (1) {
        cliAddrLen = sizeof(echoClntAddr);
        recvMsgSize = recvfrom(sock, buffer, ECHOMAX, 0,
                               (struct sockaddr *)&echoClntAddr, &cliAddrLen);
        if (recvMsgSize < 0) {
            ErrorHandler("recvfrom() failed");
            continue;
        }
        buffer[recvMsgSize] = '\0';

        if (recvMsgSize == 1) {

            char upper = (char)toupper((unsigned char)buffer[0]);
            if (sendto(sock, &upper, 1, 0, (struct sockaddr *)&echoClntAddr,
                       sizeof(echoClntAddr)) != 1)
                ErrorHandler("sendto() sent different number of bytes than expected");
        } else {

            struct hostent *host = gethostbyaddr((char *)&echoClntAddr.sin_addr,
                                                 sizeof(echoClntAddr.sin_addr), AF_INET);
            const char *name = (host != NULL) ? host->h_name
                                              : inet_ntoa(echoClntAddr.sin_addr);
            printf("%s ricevuto dal client con nomehost: %s\n", buffer, name);

            if (sendto(sock, "OK", 2, 0, (struct sockaddr *)&echoClntAddr,
                       sizeof(echoClntAddr)) != 2)
                ErrorHandler("sendto() sent different number of bytes than expected");
        }
    }

    closesocket(sock);
    ClearWinSock();
    return EXIT_SUCCESS;
}
