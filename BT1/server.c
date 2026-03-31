#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/select.h>

#define PORT 12345
#define MAX_CLIENTS 30

typedef struct {
    int step;       // 1: nhập tên, 2: nhập MSSV
    char name[100];
} ClientState;

int main() {
    int server_fd, new_socket, client_sockets[MAX_CLIENTS];
    ClientState states[MAX_CLIENTS];

    fd_set readfds;
    int max_sd, sd;
    struct sockaddr_in address;
    int addrlen = sizeof(address);

    char buffer[1024];

    // init
    for (int i = 0; i < MAX_CLIENTS; i++) {
        client_sockets[i] = 0;
        states[i].step = 1;
        memset(states[i].name, 0, sizeof(states[i].name));
    }

    // tạo socket
    if ((server_fd = socket(AF_INET, SOCK_STREAM, 0)) == 0) {
        perror("socket failed");
        exit(EXIT_FAILURE);
    }

    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(PORT);

    // bind
    if (bind(server_fd, (struct sockaddr *)&address, sizeof(address)) < 0) {
        perror("bind failed");
        exit(EXIT_FAILURE);
    }

    // listen
    if (listen(server_fd, 5) < 0) {
        perror("listen");
        exit(EXIT_FAILURE);
    }

    printf("Server running on port %d...\n", PORT);

    while (1) {
        FD_ZERO(&readfds);
        FD_SET(server_fd, &readfds);
        max_sd = server_fd;

        // add client sockets
        for (int i = 0; i < MAX_CLIENTS; i++) {
            sd = client_sockets[i];
            if (sd > 0) FD_SET(sd, &readfds);
            if (sd > max_sd) max_sd = sd;
        }

        if (select(max_sd + 1, &readfds, NULL, NULL, NULL) < 0) {
            perror("select error");
            continue;
        }

        // new connection
        if (FD_ISSET(server_fd, &readfds)) {
            if ((new_socket = accept(server_fd, (struct sockaddr *)&address, (socklen_t*)&addrlen)) < 0) {
                perror("accept");
                continue;
            }

            printf("New connection: socket fd = %d\n", new_socket);

            for (int i = 0; i < MAX_CLIENTS; i++) {
                if (client_sockets[i] == 0) {
                    client_sockets[i] = new_socket;
                    states[i].step = 1;

                    send(new_socket, "Nhap ho ten:\n", 15, 0);
                    break;
                }
            }
        }

        // handle clients
        for (int i = 0; i < MAX_CLIENTS; i++) {
            sd = client_sockets[i];

            if (sd > 0 && FD_ISSET(sd, &readfds)) {
                int valread = read(sd, buffer, sizeof(buffer) - 1);

                if (valread <= 0) {
                    printf("Client disconnected: fd = %d\n", sd);
                    close(sd);
                    client_sockets[i] = 0;
                } else {
                    buffer[valread] = '\0';

                    // xóa newline
                    buffer[strcspn(buffer, "\r\n")] = 0;

                    if (states[i].step == 1) {
                        strncpy(states[i].name, buffer, sizeof(states[i].name) - 1);
                        states[i].name[sizeof(states[i].name) - 1] = '\0';

                        states[i].step = 2;
                        send(sd, "Nhap MSSV:\n", 12, 0);
                    } else {
                        if (strlen(buffer) == 0 || strlen(buffer) > 20) {
                            send(sd, "MSSV khong hop le!\n", 22, 0);
                            send(sd, "Nhap MSSV:\n", 12, 0);
                            continue;
                        }

                        char email[200];

                        char name_copy[100];
                        strncpy(name_copy, states[i].name, sizeof(name_copy) - 1);
                        name_copy[sizeof(name_copy) - 1] = '\0';

                        char *words[10];
                        int count = 0;

                        char *token = strtok(name_copy, " ");
                        while (token != NULL && count < 10) {
                            words[count++] = token;
                            token = strtok(NULL, " ");
                        }

                        if (count == 0) {
                            send(sd, "Ten khong hop le!\n", 20, 0);
                            send(sd, "Nhap ho ten:\n", 15, 0);
                            states[i].step = 1;
                            continue;
                        }

                        char *last_name = words[count - 1];

                        char initials[10] = {0};
                        for (int j = 0; j < count - 1; j++) {
                            initials[j] = words[j][0];
                        }

                        char mssv_cut[20];
                        if (strlen(buffer) > 2) {
                            strncpy(mssv_cut, buffer + 2, sizeof(mssv_cut) - 1);
                            mssv_cut[sizeof(mssv_cut) - 1] = '\0';
                        } else {
                            strcpy(mssv_cut, buffer);
                        }

                        snprintf(email, sizeof(email),
                                "%s.%s%s@sis.hust.edu.vn\n",
                                last_name, initials, mssv_cut);

                        send(sd, email, strlen(email), 0);

                        // reset
                        states[i].step = 1;
                        send(sd, "Nhap ho ten:\n", 15, 0);
                    }
                }
            }
        }
    }

    return 0;
}