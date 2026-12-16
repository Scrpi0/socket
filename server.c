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

    // Résolution passive pour écouter sur IPv6 et IPv4 
    struct addrinfo *res, hints = {0};
    hints.ai_flags = AI_PASSIVE;
    hints.ai_family = AF_INET6;
    hints.ai_socktype = SOCK_STREAM;

    int status;
    if ((status = getaddrinfo(NULL, argv[1], &hints, &res)) != 0)
    {
        fprintf(stderr, "getaddrinfo : %s\n", gai_strerror(status));
        exit(EXIT_FAILURE);
    }

    // Création du socket TCP 
    int sockfd = socket(res->ai_family, res->ai_socktype, res->ai_protocol);
    if (sockfd == -1)
    {
        perror("socket");
        freeaddrinfo(res);
        exit(EXIT_FAILURE);
    }

    int option = 0; // désactiver v6only pour accepter aussi IPv4 
    setsockopt(sockfd, IPPROTO_IPV6, IPV6_V6ONLY, &option, sizeof option);

    int reuse = 1; // permettre de relancer le serveur sur le même port sans attendre TIME_WAIT
    setsockopt(sockfd, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof reuse);

    // Association socket / adresse et mise en écoute 
    if (bind(sockfd, res->ai_addr, res->ai_addrlen) == -1)
    {
        perror("bind");
        close(sockfd);
        freeaddrinfo(res);
        exit(EXIT_FAILURE);
    }
    freeaddrinfo(res);

    if (listen(sockfd, 5) == -1)
    {
        perror("listen");
        close(sockfd);
        exit(EXIT_FAILURE);
    }

    printf("Serveur TCP en écoute sur le port %s...\n", argv[1]);
    fflush(stdout);

    while (1)
    {
        struct sockaddr_storage ss;
        struct sockaddr *s = (struct sockaddr *)&ss;
        socklen_t addrlen = sizeof ss;

        int new_sockfd = accept(sockfd, s, &addrlen); // attente connexion entrante 
        if (new_sockfd == -1)
        {
            perror("accept");
            continue;
        }

        // Résolution de l'adresse du client 
        char host[NI_MAXHOST];
        char port[NI_MAXSERV];
        if (getnameinfo(s, addrlen, host, NI_MAXHOST, port, NI_MAXSERV,
                        NI_NUMERICHOST | NI_NUMERICSERV) == 0)
        {
            printf("Client connecté : %s:%s\n", host, port);
        }

        // Réception et réponse en mode flux 
        char buf[SIZE] = {0};
        ssize_t n = recv(new_sockfd, buf, SIZE - 1, 0);
        if (n > 0)
        {
            buf[n] = '\0';
            printf("Reçu : %s\n", buf);
            const char *msg = "Bien reçu !\n";
            if (send(new_sockfd, msg, strlen(msg), 0) == -1)
            {
                perror("send");
            }
        }
        else if (n == -1)
        {
            perror("recv");
        }
        fflush(stdout);
        close(new_sockfd);
    }

    close(sockfd);
    return EXIT_SUCCESS;
}
