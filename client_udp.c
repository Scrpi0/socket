#define _POSIX_C_SOURCE 200809L

#include <netdb.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

#define SIZE 1024

int main(int argc, char *argv[])
{
    if (argc != 4)
    {
        fprintf(stderr, "Usage : %s <host> <message> <port>\n", argv[0]);
        exit(EXIT_FAILURE);
    }

    const char *host = argv[1];
    const char *msg = argv[2];
    const char *port = argv[3];

    // Résolution d'adresse en mode paquet UDP 
    struct addrinfo *res, *p, hints = {0};
    hints.ai_family = AF_UNSPEC;    // IPv4 et IPv6
    hints.ai_socktype = SOCK_DGRAM; // mode paquet
    hints.ai_protocol = IPPROTO_UDP;

    int status;
    if ((status = getaddrinfo(host, port, &hints, &res)) != 0)
    {
        fprintf(stderr, "getaddrinfo : %s\n", gai_strerror(status));
        exit(EXIT_FAILURE);
    }

    // Boucle à travers les résultats pour créer le socket UDP 
    int sockfd = -1;
    for (p = res; p != NULL; p = p->ai_next)
    {
        if ((sockfd = socket(p->ai_family, p->ai_socktype, p->ai_protocol)) != -1)
        {
            break;
        }
        perror("socket");
    }

    if (sockfd == -1)
    {
        fprintf(stderr, "échec de création du socket\n");
        freeaddrinfo(res);
        exit(EXIT_FAILURE);
    }

    // Envoi du datagramme au serveur 
    if (sendto(sockfd, msg, strlen(msg), 0, p->ai_addr, p->ai_addrlen) == -1)
    {
        perror("sendto");
        close(sockfd);
        freeaddrinfo(res);
        exit(EXIT_FAILURE);
    }

    freeaddrinfo(res);

    // Réception de la réponse du serveur 
    char buf[SIZE] = {0};
    ssize_t n = recvfrom(sockfd, buf, SIZE - 1, 0, NULL, NULL);
    if (n == -1)
    {
        perror("recvfrom");
        close(sockfd);
        exit(EXIT_FAILURE);
    }
    buf[n] = '\0';
    printf("%s", buf);

    close(sockfd);
    return EXIT_SUCCESS;
}
