#include <sys/socket.h>
#include <netdb.h>
#include <stdlib.h>
#include <stdio.h>

int main(int argc, char *argv[])
{
    (void)argc;
    char *host, *path, *port;
    host = argv[1];
    path = argv[2];
    port = argv[3];
    (void)path;

    struct addrinfo *res, *p, hints = {0};
    hints.ai_family = AF_UNSPEC;

    // IPv4 et IPv6
    hints.ai_socktype = SOCK_DGRAM;

    // mode paquet
    hints.ai_protocol = IPPROTO_TCP; // protocole UDP

    int status;
    // Résoudre l'adresse IP du nom d'hôte "localhost" et le service "12345"
    if ((status = getaddrinfo(host, port, &hints, &res)) != 0)
    {
        fprintf(stderr, "getaddrinfo : %s\n", gai_strerror(status));
        exit(EXIT_FAILURE);
    }

    // Boucle à travers les résultats pour créer un socket UDP
    int sockfd = -1;
    for (p = res; p != NULL && sockfd == -1; p = p->ai_next)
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
        close (sockfd);
        sockfd=-1;
    }

    if (sockfd == -1)
    {
        fprintf(stderr, "échec de création du socket\n");
        exit(EXIT_FAILURE);
    }

    char buf[1024];
    // Envoyer un message via UDP
    int n =recv(sockfd, buf,sizeof buf,0);
    buf[n]='\0';
    printf ("%s", buf);

    freeaddrinfo(res); // libérer la mémoire
}