#define _POSIX_C_SOURCE 200809L

#include <netdb.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

static int send_all(int sockfd, const char *buf, size_t len)
{
    size_t sent = 0;
    while (sent < len)
    {
        ssize_t n = send(sockfd, buf + sent, len - sent, 0);
        if (n == -1)
        {
            return -1;
        }
        sent += (size_t)n;
    }
    return 0;
}

int main(int argc, char *argv[])
{
    if (argc != 4)
    {
        fprintf(stderr, "Usage : %s <host> <path> <port>\n", argv[0]);
        return EXIT_FAILURE;
    }

    const char *host = argv[1];
    const char *path = argv[2];
    const char *port = argv[3];

    struct addrinfo *res = NULL, *p = NULL, hints = {0};
    hints.ai_family = AF_UNSPEC;     // IPv4 et IPv6
    hints.ai_socktype = SOCK_STREAM; // mode flux (TCP)
    hints.ai_protocol = IPPROTO_TCP; // protocole TCP

    int status;
    // Résoudre l'adresse IP du nom d'hôte et du service/port
    if ((status = getaddrinfo(host, port, &hints, &res)) != 0)
    {
        fprintf(stderr, "getaddrinfo : %s\n", gai_strerror(status));
        return EXIT_FAILURE;
    }

    // Boucle à travers les résultats pour créer et connecter un socket TCP
    int sockfd = -1;
    for (p = res; p != NULL; p = p->ai_next)
    {
        if ((sockfd = socket(p->ai_family, p->ai_socktype, p->ai_protocol)) == -1)
        {
            perror("socket");
            continue;
        }
        if (connect(sockfd, p->ai_addr, p->ai_addrlen) == 0)
        {
            break;
        }
        perror("connect");
        close(sockfd);
        sockfd = -1;
    }

    freeaddrinfo(res); // libérer la mémoire

    if (sockfd == -1)
    {
        fprintf(stderr, "échec de connexion au serveur\n");
        return EXIT_FAILURE;
    }

    // Envoyer le message (path) via TCP
    if (send_all(sockfd, path, strlen(path)) == -1)
    {
        perror("send");
        close(sockfd);
        return EXIT_FAILURE;
    }

    // Recevoir la réponse en mode flux jusqu'à la fermeture par le serveur
    char buf[1024];
    ssize_t n;
    while ((n = recv(sockfd, buf, sizeof buf - 1, 0)) > 0)
    {
        buf[n] = '\0';
        printf("%s", buf);
    }
    if (n == -1)
    {
        perror("recv");
        close(sockfd);
        return EXIT_FAILURE;
    }

    close(sockfd);
    return EXIT_SUCCESS;
}