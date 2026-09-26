// #include <3ds.h>
#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <unistd.h>

/* to-do
test tcp client connection code for a single (ip,port)
track connection efficacy
apply this systematically to a many ips and ports (research which IPs are appropriate for local)
*/

int validate_port(int port) {
    if (port < 1 || port > 65535) {
        return -1;
    } else {
        return 0;
    }
}

int tcp_probe(char *host, int port) {
    if (validate_port(port) == -1) {
        printf("# invalid port: must be in [1,65535]");
        return -1;
    }
    int client_fd;
    int flags;
    struct sockaddr_in target_addr = {0}; // initialize all members to 0, probably not necessary here, but useful for .sin_zero which is used in padding
    target_addr.sin_family = AF_INET; // ipv4 only
    target_addr.sin_port = htons(port); // port to short bytes, network ordered
    // convert ip to bytes in network order
    if (inet_pton(AF_INET, host, &target_addr.sin_addr) <=0 ) {
        printf(
            "# inet_pton (IP addr conversion) error\n"
        );
        return -1;
    }
    // make socket
    if ( (client_fd = socket(AF_INET, SOCK_STREAM, 0)) == -1 ) {
        printf("# socket creation error\n");
        return -1;
    }

    // get flags for socket file descriptor
    flags = fcntl(client_fd, F_GETFL, 0);
    if (flags == -1 || fcntl(client_fd, F_SETFL, flags | O_NONBLOCK) == -1) {
        printf("# fcntl error\n");
        close(client_fd);
        return -1;
    }
    // attempt connection
    if ( (connect(client_fd, (struct sockaddr*)&target_addr, sizeof(target_addr)) ) == -1) {
        // connection failed immediately
        if (errno != EINPROGRESS) {
            printf("# connection error\n");
            close(client_fd);
            return -1;
        }
        // connection is still being established
        fd_set writefds; // collection of file descriptors (fd); select() requires an fd set
        FD_ZERO(&writefds); // clear the set
        FD_SET(client_fd, &writefds); // add socket fd to set
        // wait up to 1 sec + 0 microsec for connection to finish
        struct timeval timeout = {
            .tv_sec = 1,
            .tv_usec = 0
        };
        // select() allows us to wait for connection to finish
        // status>0 connection succeeded
        int status = select(
            client_fd + 1, // this arg is #fds considered by select(). it starts from zero, so add 1
            NULL, // fds for reading
            &writefds, // fds for writing
            NULL, // fds for "exceptional conditions"
            &timeout // max waittime
        );
        // timeout
        if (status == 0) {
            printf("# connection timeout\n");
            close(client_fd);
            return -1;
        }
        // select() error
        if (status == -1) {
            printf("# select error\n");
            close(client_fd);
            return -1;
        }
        // verify connection successful
        int socket_error;
        socklen_t len = sizeof(socket_error);
        if (getsockopt(
                client_fd,
                SOL_SOCKET,
                SO_ERROR,
                &socket_error,
                &len
            ) == -1
        ) {
            printf("# getsockopt error\n");
            close(client_fd);
            return -1;
        }
        // connection failed
        if (socket_error != 0) {
            printf("# connection failed\n");
            close(client_fd);
            return -1;
        }
    }
    close(client_fd); // cleanup df
    return 0;
}

int main(int argc, char const* argv[]) {
    int result_pass, result_fail;
    result_pass = tcp_probe("127.0.0.1", 8080);
    result_fail = tcp_probe("127.0.0.1", 64122);
    printf("# result_pass=%d result_fail%d\n", result_pass, result_fail);
    return 0;
}

// int main(void)
// {
//     gfxInitDefault();
//     consoleInit(GFX_TOP, NULL);

//     printf("Hello from nmap3ds!\n");
//     printf("libctru is working.\n");
//     printf("\nPress START to exit.");

//     while (aptMainLoop())
//     {
//         hidScanInput();

//         if (hidKeysDown() & KEY_START)
//             break;

//         gfxFlushBuffers();
//         gfxSwapBuffers();
//         gspWaitForVBlank();
//     }

//     gfxExit();

//     return 0;
// }