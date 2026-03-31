#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/select.h>

#define BUFFER_SIZE 1024

int main(int argc, char *argv[]) {
    if (argc != 4) {
        printf("Usage: %s port_s ip_d port_d\n", argv[0]);
        return 1;
    }

    int port_s = atoi(argv[1]);
    char *ip_d = argv[2];
    int port_d = atoi(argv[3]);

    int sockfd;
    struct sockaddr_in my_addr, dest_addr;
    char buffer[BUFFER_SIZE];

    // tạo socket UDP
    sockfd = socket(AF_INET, SOCK_DGRAM, 0);

    // bind cổng local
    memset(&my_addr, 0, sizeof(my_addr));
    my_addr.sin_family = AF_INET;
    my_addr.sin_addr.s_addr = INADDR_ANY;
    my_addr.sin_port = htons(port_s);

    if (bind(sockfd, (struct sockaddr *)&my_addr, sizeof(my_addr)) < 0) {
        perror("bind failed");
        exit(1);
    }

    // cấu hình địa chỉ đích
    memset(&dest_addr, 0, sizeof(dest_addr));
    dest_addr.sin_family = AF_INET;
    dest_addr.sin_port = htons(port_d);
    inet_pton(AF_INET, ip_d, &dest_addr.sin_addr);

    printf("UDP Chat started on port %d...\n", port_s);

    fd_set readfds;

    while (1) {
        FD_ZERO(&readfds);
        FD_SET(0, &readfds);       // stdin
        FD_SET(sockfd, &readfds);  // socket

        int maxfd = sockfd;

        select(maxfd + 1, &readfds, NULL, NULL, NULL);

        // 📥 nhận dữ liệu
        if (FD_ISSET(sockfd, &readfds)) {
            socklen_t addr_len = sizeof(dest_addr);
            int len = recvfrom(sockfd, buffer, BUFFER_SIZE - 1, 0,
                               (struct sockaddr *)&dest_addr, &addr_len);

            if (len > 0) {
                buffer[len] = '\0';
                printf("\n[Received]: %s\n", buffer);
                printf("You: ");
                fflush(stdout);
            }
        }

        // 📤 gửi dữ liệu
        if (FD_ISSET(0, &readfds)) {
            fgets(buffer, BUFFER_SIZE, stdin);

            sendto(sockfd, buffer, strlen(buffer), 0,
                   (struct sockaddr *)&dest_addr, sizeof(dest_addr));
        }
    }

    close(sockfd);
    return 0;
}