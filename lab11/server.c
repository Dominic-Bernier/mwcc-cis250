#include <stdio.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#define PORT 9000
#define BUFFER_SIZE 1024

int main(void)
{
    char buffer[BUFFER_SIZE];
    struct sockaddr_in address = {0};

    int server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd == -1) {
        perror("socket");
        return 1;
    }

    address.sin_family = AF_INET;
    address.sin_port = htons(PORT);
    address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);

    if (bind(server_fd, (struct sockaddr *)&address, sizeof(address)) == -1) {
        perror("bind");
        return 1;
    }

    if (listen(server_fd, 5) == -1) {
        perror("listen");
        return 1;
    }

    printf("Server listening on port %d\n", PORT);

    // Accept one client at a time
    while (1) {
        printf("Waiting for a client...\n");
        int client_fd = accept(server_fd, NULL, NULL);
        if (client_fd == -1) {
            perror("accept");
            continue;
        }
        printf("Client connected.\n");

        // Keep echoing until client disconnects
        while (1) {
            ssize_t received = recv(client_fd, buffer, sizeof(buffer), 0);
            if (received == -1) {
                perror("recv");
                break;
            }
            if (received == 0) {
                break;
            }

            // Send back exact bytes recv() returned
            ssize_t sent = 0;
            while (sent < received) {
                ssize_t n = send(client_fd, buffer + sent, received - sent, MSG_NOSIGNAL);
                if (n == -1) {
                    perror("send");
                    break;
                }
                sent += n;
            }
            if (sent < received) {
                break;
            }
            printf("Echoed %zd bytes.\n", sent);
        }

        if (close(client_fd) == -1) {
            perror("close");
        }
        printf("Client disconnected.\n");
    }
}

