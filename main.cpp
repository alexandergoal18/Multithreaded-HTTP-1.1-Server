#include <sys/socket.h> // socket, bind, listen, accept, recv
#include <netinet/in.h> // sockaddr_in, INADDR_LOOPBACK
#include <arpa/inet.h>  // htons, inet_pton
#include <unistd.h>     // close
#include <cerrno>       // errno
#include <cstring>      // strerror
#include <iostream>     // cout, cerr
#include <string>
const char *src = "127.0.1.1";
const char *msgstart = ">>>";
int main()
{
    int fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0)
    {
        perror("socket failed");
        exit(-1);
    }
    sockaddr_in s{};
    s.sin_family = AF_INET;
    s.sin_port = htons(8080);
    if (inet_pton(AF_INET, src, &s.sin_addr) != 1)
    {
        perror("creating ipv4 address failed");
        exit(-1);
    }

    if (bind(fd, (sockaddr *)&s, sizeof(s)) == -1)
    {
        perror("bind failed");
        exit(-1);
    }
    if (listen(fd, 1) == -1)
    {
        perror("server couldnt listen");
        exit(-1);
    }
    sockaddr_in guestsock;
    socklen_t lengthsock = sizeof(guestsock);
    int socket_desc = accept(fd, (sockaddr *)&guestsock, &lengthsock);
    if (socket_desc == -1)
    {
        perror("couldnt accept client");
        exit(-1);
    }
    char ip_string[INET_ADDRSTRLEN];
    const char *result = inet_ntop(AF_INET, &guestsock.sin_addr, ip_string, sizeof(ip_string));
    if (result == nullptr)
    {
        perror("inet_ntop failed");
    }
    std::cout << "Client IP: " << ip_string << '\n'
              << "Client port: " << ntohs(guestsock.sin_port) << '\n';
    std::cout << "Client socket descriptor: " << socket_desc << '\n';

    char buf[20];
    ssize_t received = 1;
    while ((received = recv(socket_desc, buf, sizeof(buf), 0)))
    {
        if (received < 0)
        {
            perror("error receiving bytes");
            break;
        }
        if (received > 0)
        {
            send(socket_desc, msgstart, 3, 0);
            int senderrorflag = 1;
            std::cout.write(buf, received);
            ssize_t sentbytes = 0;
            while (sentbytes != received)
            {
                ssize_t sent = send(socket_desc, buf + sentbytes, received - sentbytes, 0);
                if (sent == -1)
                {
                    perror("cant send bytes");
                    senderrorflag = 0;
                    break;
                }
                else
                {
                    sentbytes += sent;
                }
            }
            if (senderrorflag == 0)
            {
                break;
            }
        }
    }
    close(socket_desc);
    close(fd);
}