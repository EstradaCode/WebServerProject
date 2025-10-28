#include <winsock2.h>
#include <ws2tcpip.h>
#include <stdio.h>
#include <unistd.h>
#include <errno.h>
#include <string.h>
#include <stdlib.h>
// inicio winsock para su uso 
static int init_winsock(void) { 
    WSADATA wsa; 
    int r = WSAStartup(MAKEWORD(2,2), &wsa); 
    if (r != 0) { printf("WSAStartup failed: %d\n", r); 
        return 0; }     
    return 1; 
}

int main(void) {
    if (!init_winsock()) return 1;

    // Creo el socket listener (IPv4, TCP)
    SOCKET lsock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (lsock == INVALID_SOCKET) {
        printf("socket() failed: %d\n", WSAGetLastError());
        WSACleanup();
        return 1;
    }

    BOOL yes = 1;
    setsockopt(lsock, SOL_SOCKET, SO_REUSEADDR, (const char*)&yes, sizeof(yes));

    // bind a 0.0.0.0:8080
    SOCKADDR_IN addr = {0};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY); // convierto el entero a la notación de red ip
    addr.sin_port = htons(8080); // puerto reservado del servicio

    if (bind(lsock, (SOCKADDR*)&addr, sizeof(addr)) == SOCKET_ERROR) {
        printf("bind() failed: %d\n", WSAGetLastError());
        closesocket(lsock);
        WSACleanup();
        return 1;
    }

    // 3) listen
    if (listen(lsock, SOMAXCONN) == SOCKET_ERROR) {
        printf("listen() failed: %d\n", WSAGetLastError());
        closesocket(lsock);
        WSACleanup();
        return 1;
    }
    printf("[blocking-win] listening on :8080\n");

    // configuro un Timeout de lectura
    DWORD rcv_timeout_ms = 10000;
    setsockopt(lsock, SOL_SOCKET, SO_RCVTIMEO, (const char*)&rcv_timeout_ms, sizeof(rcv_timeout_ms));

    for (;;) {
        // accept — BLOQUEAnte hasta que llega un cliente
        SOCKADDR_IN cli; int clen = sizeof(cli);
        SOCKET c = accept(lsock, (SOCKADDR*)&cli, &clen);
        if (c == INVALID_SOCKET) {
            int e = WSAGetLastError();
            if (e == WSAEINTR) continue;
            printf("accept() failed: %d\n", e);
            break;
        }

        //leo la request (forma bloqueante)
        char buf[8192];
        int n = recv(c, buf, sizeof(buf)-1, 0);
        if (n == SOCKET_ERROR) {
            printf("recv() failed: %d\n", WSAGetLastError());
            closesocket(c);
            continue;
        }
        if (n < 0) n = 0;
        buf[n] = '\0';

        const char *body = "Hola mundo desde mi Winsock server bloqueante :3\r\n";
        char hdr[256];
       int len = snprintf(hdr, sizeof(hdr),
        "HTTP/1.0 200 OK\r\n"
        "Content-Type: text/plain\r\n"
        "Content-Length: %u\r\n"
         "Connection: close\r\n\r\n",
        (unsigned)strlen(body));

        send(c, hdr, len, 0);
        send(c, body, (int)strlen(body), 0);

        closesocket(c);
    }

    closesocket(lsock);
    WSACleanup();
    return 0;
}
