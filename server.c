#include <arpa/inet.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <unistd.h>

#define PORT 8080
#define BUF_SIZE 4096

int main(void) {
    int server_fd = socket(AF_INET, SOCK_STREAM, 0);

    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(PORT);

    bind(server_fd, (struct sockaddr *)&addr, sizeof(addr));
    listen(server_fd, 10);

    printf("listening on http://localhost:%d\n", PORT);

    while (1) {
        int client_fd = accept(server_fd, NULL, NULL);
        if (client_fd < 0) continue;

        char req[BUF_SIZE];
        read(client_fd, req, sizeof(req) - 1);

        int img_fd = open("image.jpg", O_RDONLY);
        if (img_fd < 0) {
            const char *resp =
                "HTTP/1.1 404 Not Found\r\n"
                "Content-Length: 0\r\n"
                "\r\n";
            write(client_fd, resp, strlen(resp));
            close(client_fd);
            continue;
        }

        struct stat st;
        fstat(img_fd, &st);

        char header[256];
        int header_len = snprintf(
            header, sizeof(header),
            "HTTP/1.1 200 OK\r\n"
            "Content-Type: image/jpeg\r\n"
            "Content-Length: %ld\r\n"
            "\r\n",
            st.st_size
        );
        write(client_fd, header, header_len);

        char buf[BUF_SIZE];
        ssize_t n;
        while ((n = read(img_fd, buf, sizeof(buf))) > 0) {
            write(client_fd, buf, n);
        }

        close(img_fd);
        close(client_fd);
    }

    close(server_fd);
    return 0;
}
