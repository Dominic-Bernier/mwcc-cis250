#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#define PORT 9000
#define BUFFER_SIZE 1024

int main(void)
{
    char message[BUFFER_SIZE];
    char reply[BUFFER_SIZE];
    struct sockaddr_in address = {0};

    int client_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (client_fd == -1) {
        perror("socket");
        return 1;
    }

    address.sin_family = AF_INET;
    address.sin_port = htons(PORT);
    address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);

    if (connect(client_fd, (struct sockaddr *)&address, sizeof(address)) == -1) {
        perror("connect");
        return 1;
    }

    printf("Connected. Type exit to quit.\n");
    int new_line = 1;

    while (1) {
        if (new_line) {
            printf("Enter message: ");
            if (fflush(stdout) == EOF) {
                perror("fflush");
                return 1;
            }
        }

        if (fgets(message, sizeof(message), stdin) == NULL) {
            if (ferror(stdin)) {
                perror("fgets");
                return 1;
            }
            break;
        }

        if (new_line && strcmp(message, "exit\n") == 0) {
            break;
        }

        size_t length = strlen(message);
        size_t sent = 0;
        while (sent < length) {
            ssize_t n = send(client_fd, message + sent, length - sent, MSG_NOSIGNAL);
            if (n == -1) {
                perror("send");
                return 1;
            }
            sent += n;
        }

        // TCP can split the reply across multiple recv() calls
        size_t received = 0;
        while (received < length) {
            ssize_t n = recv(client_fd, reply + received, length - received, 0);
            if (n == -1) {
                perror("recv");
                return 1;
            }
            if (n == 0) {
                printf("Server disconnected.\n");
                return 1;
            }
            received += n;
        }

        reply[received] = '\0';
        if (new_line) {
            printf("Echo: ");
        }
        printf("%s", reply);

        // Only prompt again after a complete line
        new_line = (strchr(message, '\n') != NULL);
    }

    if (close(client_fd) == -1) {
        perror("close");
        return 1;
    }
    return 0;
}

