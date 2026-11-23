#include <3ds.h>
#include <arpa/inet.h> // converting IP addresses to and from bytes
#include <errno.h> // error handling
#include <fcntl.h> // socket file descriptor flag control
#include <inttypes.h> // uint32_t printing
#include <malloc.h> // memory allocation
#include <netinet/in.h> // struct in_addr
#include <stdio.h> // input and output
#include <stdlib.h>
#include <stdint.h> // uint32_t and other types
#include <stdarg.h>
#include <string.h>
#include <sys/select.h> //
#include <sys/socket.h>
#include <unistd.h>
// socket 
// https://github.com/devkitPro/3ds-examples/blob/master/network/sockets/source/sockets.c
#define SOC_ALIGN       0x1000
#define SOC_BUFFERSIZE  0x100000
s32 sock = -1, csock = -1;


struct network_info {
    struct in_addr ip;
    struct in_addr netmask;
};

// map of services to ports
struct service {
    int port;
    char *name;
};

struct service service_map[] = {
    {22, "ssh"},
    {23, "telnet"}, // unencrypted remote shell
    {53, "dns"},
    {80, "http"},
    {443, "https"},
    {445, "smb"}, // "server message block", network file sharing
    {631, "iip"}, // printing
    {8000, "http-alt"},
    {8080, "http-alt"}
};
// each element is fixed size. div total by a single element gives # elements
int n_services = sizeof(service_map) / sizeof(service_map[0]);

// populate network info
int get_network_info(struct network_info *info) {
    // in_addr struct needed for SOCU_GetIPInfo call
    struct in_addr broadcast;
    return SOCU_GetIPInfo(
        &info->ip,
        &info->netmask,
        &broadcast
    );
}

// get range of hosts on private network
void set_host_range(struct network_info *info, uint32_t range[]) {
    // convert network byte order to host order
    uint32_t ip=ntohl(info->ip.s_addr);
    uint32_t netmask=ntohl(info->netmask.s_addr);
    // network is bitwise AND of IP and netmask
    uint32_t network = ip & netmask;
    // broadcast address is OR of nsetwork addr and NOT of netmask
    uint32_t broadcast = network | ~netmask;
    range[0] = network + 1;
    range[1] = broadcast - 1;
}

int validate_port(int port) {
    if (port < 1 || port > 65535) {
        return -1;
    } else {
        return 0;
    }
}

int tcp_probe(char *host, int port, int waittime) {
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
    if ((connect(client_fd, (struct sockaddr*)&target_addr, sizeof(target_addr))) == -1) {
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
        // wait up to waittime sec + 0 microsec for connection to finish
        struct timeval timeout = {
            .tv_sec = waittime,
            .tv_usec = 0
        };
        // select() allows us to wait for connection to finish
        // status>0 socket is ready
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
        if (status > 0) {
            printf("# socket is ready\n");
            // getsockopt() approach would set SO_ERROR = -26 when socket was ready
            // workaround is to reconnect 
            // https://github.com/devkitPro/libctru/issues/412
            int result = connect(
                client_fd,
                (struct sockaddr*)&target_addr,
                sizeof(target_addr)
            );
            int connect_errno = errno;

            if (result == 0 || connect_errno == EISCONN) {
                printf("# connection succeeded\n");
                close(client_fd);
                return 0;
            }

            if (connect_errno == ECONNREFUSED) {
                printf("# host reachable, connection refused\n");
                close(client_fd);
                return 0;
            }

            if (connect_errno == ETIMEDOUT) {
                printf("# connection timeout\n");
                close(client_fd);
                return -1;
            }

            printf("# connection failed, errno=%d\n", errno);
            close(client_fd);
            return -1;
        }
    }
    printf("# connection immediately succeeded\n");
    close(client_fd); // cleanup fd
    return 0;
}

void print_top(int row, int col, char *text, PrintConsole *screen) {
    consoleSelect(screen);
	//To move the cursor you have to print "\x1b[r;cH"; r=row, c=column
    // r/c are zero-indexed, but apparently this is automatically handled
    // e.g., r=1 -> row 0. So, when passing use r,c >=1
	//The top screen has 30 rows and 50 columns
	printf("\x1b[%d;%dH%s", row, col, text);
}

void print_bottom(int row, int col, char *text, PrintConsole *screen) {
    consoleSelect(screen);
	//To move the cursor you have to print "\x1b[r;cH"; r=row, c=column
    // r/c are zero-indexed, but apparently this is automatically handled
    // e.g., r=1 -> row 0. So, when passing use r,c >=1
	//The bottom screen has 30 rows and 40 columns
	printf("\x1b[%d;%dH%s", row, col, text);
}

int main(int argc, char const* argv[]) {
    char ip_str[INET_ADDRSTRLEN];
    char netmask_str[INET_ADDRSTRLEN];
    char host_start_str[INET_ADDRSTRLEN];
    char host_end_str[INET_ADDRSTRLEN];
    char host_query_str[INET_ADDRSTRLEN];
    int port_query;
    int result;
    int interrupt = 0;
    char *service;
    uint32_t host_query;
    gfxInitDefault();
    // register gfxExit to be run when app quits
	// this can help simplify error handling
	atexit(gfxExit);
    PrintConsole topscreen, bottomscreen;
	//Initialize console for both screen using the two different PrintConsole we have defined
	consoleInit(GFX_TOP, &topscreen);
	consoleInit(GFX_BOTTOM, &bottomscreen);
    char message_top[(30*50)+1];
    char message_bottom[(30*40)+1];

    // necessary setup for getting network info an creating sockets for probes
    u32 *soc_buffer = (u32 *)memalign(SOC_ALIGN, SOC_BUFFERSIZE);
    if (soc_buffer == NULL) {
        print_bottom(5, 5, "failed to allocate soc buffer", &bottomscreen);
        return 1;
    }
    if (socInit(soc_buffer, SOC_BUFFERSIZE) != 0) {
        print_bottom(5, 5, "failed to initialize soc", &bottomscreen);
        free(soc_buffer);
        return 1;
    }


    char title[] = "3DS host discovery";
    char exit_info[] = "Press START to exit";
    // char prompt[] = "Press X to launch probe";
    char clear_prompt[] = "Press Y to clear bottom screen";
    char prompt[] = "Press A to begin scan";
    print_top(16, 5, title, &topscreen);
    print_top(18, 5, exit_info, &topscreen);
    print_top(20, 5, prompt, &topscreen);
    print_top(22, 5, clear_prompt, &topscreen);

    while (aptMainLoop()) {
        // Scan all inputs. This should be done once for each frame
		hidScanInput();
        //hidKeysDown returns information about which buttons have been just pressed
        // (and they weren't in the previous frame)
		u32 kDown = hidKeysDown();
        u32 kHeld = hidKeysHeld();
		if (kDown & KEY_START) break; // break in order to return to hbmenu

        // get network info
        struct network_info net_info;
        if (get_network_info(&net_info) != 0) {
            print_bottom(3, 5, "# failed to get network info\n", &bottomscreen);
        }
        if (inet_ntop(AF_INET, &net_info.ip, ip_str, sizeof(ip_str)) == NULL) {
            print_bottom(5, 5, "# IP conversion failed\n", &bottomscreen);
        }
        if (inet_ntop(AF_INET, &net_info.netmask, netmask_str, sizeof(netmask_str)) == NULL) {
            print_bottom(6, 5, "# NETMASK conversion failed\n", &bottomscreen);
        }
        // range of hosts to search
        uint32_t host_range[2];
        set_host_range(&net_info, host_range);
        struct in_addr tmp_addr = {.s_addr = htonl(host_range[0])}; // temporary struct for printing
        if (inet_ntop(AF_INET, &tmp_addr, host_start_str, sizeof(host_start_str)) == NULL) {
            print_bottom(7, 5, "# failed to show starting host \n", &bottomscreen);
        }
        tmp_addr.s_addr = htonl(host_range[1]);
        if (inet_ntop(AF_INET, &tmp_addr, host_end_str, sizeof(host_end_str)) == NULL) {
            print_bottom(8, 5, "# failed to show ending host \n", &bottomscreen);
        }
        snprintf(message_bottom, sizeof(message_bottom), "IP: %s\n", ip_str);
        print_bottom(5,5, message_bottom,&bottomscreen);
        snprintf(message_bottom, sizeof(message_bottom), "NETMASK: %s\n", netmask_str);
        print_bottom(6,5, message_bottom,&bottomscreen);
        snprintf(message_bottom, sizeof(message_bottom), "Host start: %s\n", host_start_str);
        print_bottom(7,5, message_bottom,&bottomscreen);
        snprintf(message_bottom, sizeof(message_bottom), "Host end: %s\n", host_end_str);
        print_bottom(8,5, message_bottom,&bottomscreen);
        // test incrementing IP
        uint32_t ip_next = ntohl(tmp_addr.s_addr)+1;
        snprintf(message_bottom, sizeof(message_bottom), "Broadcast host: %08" PRIx32 "\n",ip_next);
        print_bottom(9,5, message_bottom,&bottomscreen);
        // targeted test
		// if (kDown & KEY_X) {
        //     int result_pass, result_fail;
        //     result_pass = tcp_probe("10.0.0.40", 8000, 3);
        //     result_fail = tcp_probe("10.0.0.41", 8000, 3);
        //     printf("# result_pass=%d result_fail%d\n", result_pass, result_fail);
        // }
        if (kDown & KEY_Y) {
            consoleSelect(&bottomscreen);
            consoleClear();
        }
        // scan hosts
		if (kDown & KEY_A) {
            for (uint32_t i = host_range[0]; i <= host_range[1]; i++) {
            // for (uint32_t i = host_range[0]; i < host_range[0] + 1; i++) {
                // check for new inputs
                hidScanInput();
                kHeld = hidKeysHeld();
                if ((kHeld & KEY_X) || (interrupt == 1)) {
                    interrupt=1;
                    printf("# scan interrupt signaled\n");
                    break;
                }
                host_query = htonl(i);
                tmp_addr.s_addr = host_query;
                if (inet_ntop(AF_INET, &tmp_addr, host_query_str, sizeof(host_query_str)) == NULL) {
                    print_bottom(9, 5, "# failed to show query host \n", &bottomscreen);
                    continue;
                }
                // scan ports
                for (int j = 0; j < n_services; j++) {
                // for (int j = 0; j < 1; j++) {
                    hidScanInput();
                    kHeld = hidKeysHeld();
                    if ((kHeld & KEY_X) || (interrupt == 1)) {
                    printf("# scan interrupt signaled\n");
                        interrupt=1;
                        break;
                    }
                    port_query = service_map[j].port;
                    service = service_map[j].name;
                    result = tcp_probe(host_query_str, port_query, 3);
                    snprintf(
                        message_bottom, sizeof(message_bottom),
                        "host=%s port=%d service=%s result=%d\n",
                        host_query_str, port_query, service, result
                    );
                    print_bottom(10, 5, message_bottom, &bottomscreen);
                }
            }
        }
		// Flush and swap framebuffers
		gfxFlushBuffers();
		gfxSwapBuffers();
		//Wait for VBlank
		gspWaitForVBlank();

    }
    return 0;
}
