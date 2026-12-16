#define _POSIX_C_SOURCE 200809L
#define _DEFAULT_SOURCE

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
    if (argc != 2)
    {
        fprintf(stderr, "Usage : %s <port>\n", argv[0]);
        exit(EXIT_FAILURE);
    }

    // Résolution passive pour écouter en UDP sur IPv6 et IPv4 
    struct addrinfo *res, hints = {0};
    hints.ai_flags = AI_PASSIVE;
    hints.ai_family = AF_INET6;
    hints.ai_socktype = SOCK_DGRAM;
    hints.ai_protocol = IPPROTO_UDP;

    int status;
    if ((status = getaddrinfo(NULL, argv[1], &hints, &res)) != 0)
    {
        fprintf(stderr, "getaddrinfo : %s\n", gai_strerror(status));
        exit(EXIT_FAILURE);
    }

    // Création du socket UDP 
    int sockfd = socket(res->ai_family, res->ai_socktype, res->ai_protocol);
    if (sockfd == -1)
    {
        perror("socket");
        freeaddrinfo(res);
        exit(EXIT_FAILURE);
    }

    int option = 0; // désactiver v6only pour accepter aussi IPv4 
    setsockopt(sockfd, IPPROTO_IPV6, IPV6_V6ONLY, &option, sizeof option);

    // Association socket / adresse 
    if (bind(sockfd, res->ai_addr, res->ai_addrlen) == -1)
    {
        perror("bind");
        close(sockfd);
        freeaddrinfo(res);
        exit(EXIT_FAILURE);
    }
    freeaddrinfo(res);

    printf("Serveur UDP en écoute sur le port %s...\n", argv[1]);
    fflush(stdout);

    while (1)
    {
        struct sockaddr_storage ss;
        struct sockaddr *s = (struct sockaddr *)&ss;
        socklen_t addrlen = sizeof ss;

        // Réception d'un datagramme et de l'adresse de l'expéditeur 
        char buf[SIZE] = {0};
        ssize_t n = recvfrom(sockfd, buf, SIZE - 1, 0, s, &addrlen);
        if (n == -1)
        {
            perror("recvfrom");
            continue;
        }
        buf[n] = '\0';

        // Résolution de l'adresse de l'expéditeur 
        char host[NI_MAXHOST];
        char port[NI_MAXSERV];
        if (getnameinfo(s, addrlen, host, NI_MAXHOST, port, NI_MAXSERV,
                        NI_NUMERICHOST | NI_NUMERICSERV) == 0)
        {
            printf("Message de %s:%s -> %s\n", host, port, buf);
        }
        fflush(stdout);

        // Réponse à l'expéditeur via sendto 
        const char *reply = "Bien reçu !\n";
        if (sendto(sockfd, reply, strlen(reply), 0, s, addrlen) == -1)
        {
            perror("sendto");
        }
    }

    close(sockfd);
    return EXIT_SUCCESS;
}
