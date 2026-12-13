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
#include <sys/stat.h> // mkdir
#include <unistd.h>

// screen size
#define SCREEN_WIDTH 400
#define SCREEN_HEIGHT 240

// socket config
// https://github.com/devkitPro/3ds-examples/blob/master/network/sockets/source/sockets.c
#define SOC_ALIGN       0x1000
#define SOC_BUFFERSIZE  0x100000
s32 sock = -1, csock = -1;

// --- data structures

struct network_info {
    struct in_addr ip;
    struct in_addr netmask;
};

// service to port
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
    {8000, "http"},
    {25565, "minecraft"}
};

struct table {
    int m;
    int n;
    int *data;
    char (*hosts)[16]; // 15 char for IP addr + 1 for null byte
};

int n_services = sizeof(service_map) / sizeof(service_map[0]);

// --- math

int min(int a, int b) {
    if (a < b) {
        return a;
    } else {
        return b;
    }
}

// --- network operations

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
    uint32_t ip=ntohl(info->ip.s_addr); // e.g., 10.0.0.100
    uint32_t netmask=ntohl(info->netmask.s_addr); // e.g., 255.255.255.0
    // network is bitwise AND of IP and netmask
    uint32_t network = ip & netmask; // e.g., 10.0.0.0
    // broadcast address is OR of network addr and NOT of netmask
    uint32_t broadcast = network | ~netmask; // e.g., 10.0.0.255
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

// --- display

void print_top(int row, int col, char *text, PrintConsole *screen) {
    consoleSelect(screen);
	// To move the cursor you have to print "\x1b[r;cH"; r=row, c=column
    // 1-indexed
	// The top screen has 30 rows and 50 columns
	printf("\x1b[%d;%dH%s", row, col, text);
}

void print_bottom(int row, int col, char *text, PrintConsole *screen) {
    consoleSelect(screen);
	// To move the cursor you have to print "\x1b[r;cH"; r=row, c=column
    // 1-indexed
	// The bottom screen has 30 rows and 40 columns
	printf("\x1b[%d;%dH%s", row, col, text);
}

void print_table_header(PrintConsole *screen) {
    char message[50] = "host 22 23 53 80 443 445 631 8000 25565\n";
    print_top(1, 1, message, screen);
}

void print_table_row(int host_index, int screen_row, struct table *tbl, PrintConsole *screen) {
    char message[50] = {0};
    int offset = 0;
    char *host;
    int start, end;
    host = tbl->hosts[host_index];
    offset += snprintf(message, sizeof(message), "%s", host);
    start = host_index * tbl->n;
    end = start + tbl->n - 1;
    
    for (int i=start; i <= end && offset < sizeof(message); i++) {
        int result = tbl->data[i];
        int written = snprintf(
            message + offset, sizeof(message) - offset,
            "%s%d", i <= end ? " " : "", result
        );
        offset += written;
    }
    print_top(screen_row, 1, message, screen);
}

void print_table(int row_start, int row_end, struct table *tbl, PrintConsole *screen) {
    print_table_header(screen);
    int row_screen = 2;
    for (int i = row_start; i < row_end; i++) {
        print_table_row(i, row_screen, tbl, screen);
        row_screen++;
    }
}

// --- output

int write_table(struct table *tbl, char *out, int logrow, PrintConsole *screen) {
    char message_top[(30*50)+1];
    FILE *fp = fopen(out, "w");
    if (fp == NULL) {
        perror("fopen");
        return 1;
    }
    char header[50] = "host\t22\t23\t53\t80\t443\t445\t631\t8000\t25565\n";
    fprintf(fp, "%s", header);
    int rows = tbl->m;
    int cols = tbl->n;
    for (int i = 0; i < rows; i++) {
        snprintf(
            message_top, sizeof(message_top),
            "# WRITE row=%d host=%s\n",
            i, tbl->hosts[i]
        );
        print_top(logrow, 1, message_top, screen);
        fprintf(fp, "%s\t", tbl->hosts[i]);
        for (int j = 0; j < cols; j++) {
            int result = tbl->data[(i * cols) + j];
            if (j < cols - 1) {
                fprintf(fp, "%d\t", result);
            }
            else {
                fprintf(fp, "%d\n", result);
            }
        }
    }
    fclose(fp);
    return 0;
}


// static void write_u16(FILE *fp, uint16_t v)
// {
//     fputc(v&0xff,fp); // write least significant byte
//     fputc((v>>8)&0xff,fp); // write most significant byte
// }

// static void write_u32(FILE *fp, uint32_t v)
// {
//     write_u16(fp,v&0xffff); // write 2 least significant bytes
//     write_u16(fp,v>>16); // write 2 most significant bytes
// }

// int save_screenshot(const char *filename)
// {
//     u16 fb_width,fb_height;

//     u8 *fb=gfxGetFramebuffer(
//         GFX_TOP,GFX_LEFT,&fb_width,&fb_height
//     );

//     if(!fb || fb_width!=240 || fb_height!=400)
//         return -1;

//     FILE *fp=fopen(filename,"wb");
//     if(!fp)
//         return -1;

//     const uint32_t image_size=SCREEN_WIDTH*SCREEN_HEIGHT*3;

//     /* BMP file header */
//     fputc('B',fp);
//     fputc('M',fp);
//     write_u32(fp,54+image_size);
//     write_u32(fp,0);
//     write_u32(fp,54);

//     /* BMP information header */
//     write_u32(fp,40);
//     write_u32(fp,SCREEN_WIDTH);
//     write_u32(fp,SCREEN_HEIGHT);
//     write_u16(fp,1);
//     write_u16(fp,24);
//     write_u32(fp,0);
//     write_u32(fp,image_size);
//     write_u32(fp,2835);
//     write_u32(fp,2835);
//     write_u32(fp,0);
//     write_u32(fp,0);

//     /* Pixel data: BMP rows are bottom-up */
//     for(int y=SCREEN_HEIGHT-1;y>=0;y--)
//     {
//         for(int x=0;x<SCREEN_WIDTH;x++)
//         {
//             int offset=(x*fb_width+(fb_width-1-y))*3;

//             /* Framebuffer is already BGR */
//             fwrite(&fb[offset],1,3,fp);
//         }
//     }

//     int error=ferror(fp);
//     fclose(fp);

//     return error ? -1 : 0;
// }

// int read_table(char *file, int cols) {
//     FILE *fp = fopen(file, "r");
//     if (fp == NULL) {
//         perror("fopen");
//         return 1;
//     }
//     char line[15 + (2 * cols) + 1];
//     char host[16];
//     while (fgets(line, sizeof(line), fp)) {
//         // first element is host IP string
//         char *token = strtok(line, "\t\n");
//         strcpy(host, token);
//         // process remaining elements
//         while (token != NULL) {
//             int x = atoi(token);
//             printf("%d ", x);

//             token = strtok(NULL, "\t\n");
//         }

//         printf("\n");
//     }

//     fclose(fp);
//     return 0;
// }

// --- network operations

int tcp_probe(char *host, int port, PrintConsole *screen, int logrow) {
    if (validate_port(port) == -1) {
        print_bottom(logrow,1,"# invalid port. must be in [1,65535]\n",screen);
        return 0;
    }
    int client_fd;
    int flags;
    struct sockaddr_in target_addr = {0}; // initialize all members to 0, probably not necessary here, but useful for .sin_zero which is used in padding
    target_addr.sin_family = AF_INET; // ipv4 only
    target_addr.sin_port = htons(port); // port to short bytes, network ordered
    // convert ip to bytes in network order
    if (inet_pton(AF_INET, host, &target_addr.sin_addr) <=0 ) {
        print_bottom(logrow,1,"# inet_pton error\n",screen);
        return 0;
    }
    // make socket
    if ( (client_fd = socket(AF_INET, SOCK_STREAM, 0)) == -1 ) {
        print_bottom(logrow,1,"# socket creation error\n", screen);
        return 0;
    }

    // get flags for socket file descriptor
    flags = fcntl(client_fd, F_GETFL, 0);
    if (flags == -1 || fcntl(client_fd, F_SETFL, flags | O_NONBLOCK) == -1) {
        print_bottom(logrow,1,"# fcntl error\n", screen);
        close(client_fd);
        return 0;
    }
    // attempt connection
    if ((connect(client_fd, (struct sockaddr*)&target_addr, sizeof(target_addr))) == -1) {
        // connection failed immediately
        if (errno != EINPROGRESS) {
            print_bottom(logrow,1,"# connection error\n",screen);
            close(client_fd);
            return 0;
        }
        // connection is still being established
        fd_set writefds; // collection of file descriptors (fd); select() requires an fd set
        FD_ZERO(&writefds); // clear the set
        FD_SET(client_fd, &writefds); // add socket fd to set
        // timeout allowance
        struct timeval timeout = {
            .tv_sec = 0,
            .tv_usec = 500000
            // .tv_usec = 100000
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
            print_bottom(logrow,1,"# connection timeout\n",screen);
            close(client_fd);
            return 0;
        }
        // select() error
        if (status == -1) {
            print_bottom(logrow,1,"# select error\n",screen);
            close(client_fd);
            return 0;

        }
        if (status > 0) {
            // printf("# socket is ready\n");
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
                print_bottom(logrow,1,"# connection succeeded\n",screen);
                close(client_fd);
                return 1;
            }

            if (connect_errno == ECONNREFUSED) {
                print_bottom(logrow,1,"# host reachable, connection refused\n",screen);
                close(client_fd);
                return 1;
            }

            if (connect_errno == ETIMEDOUT) {
                print_bottom(logrow,1,"# connection timeout\n", screen);
                close(client_fd);
                return 0;
            }

            // printf("# connection failed, errno=%d\n", errno);
            close(client_fd);
            return 0;
        }
    }
    print_bottom(logrow,1,"# connection immediately succeeded\n", screen);
    close(client_fd); // cleanup fd
    return 1;
}

// --- main

int main(int argc, char const* argv[]) {
    char ip_str[INET_ADDRSTRLEN];
    char netmask_str[INET_ADDRSTRLEN];
    char host_start_str[INET_ADDRSTRLEN];
    char host_end_str[INET_ADDRSTRLEN];
    char host_query_str[INET_ADDRSTRLEN];
    // char path_screenshot[] = "sdmc:/HostScan/topscreen.bmp";
    int port_query;
    int result;
    int retries = 2;
    int results[retries];
    int interrupt = 0;
    int data_rows = 29;
    int row_start = 0;
    int row_end = 0;
    char *service;
    uint32_t host_query;
    struct table result_table = {
        .data = NULL,
        .hosts = NULL
    };
    int scan_complete = 0;
    if (mkdir("sdmc:/HostScan", 0777) == 0 || errno == EEXIST) {
        // Directory exists or was successfully created
    } else {
        perror("mkdir");
    }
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
    int logrow = 38;

    // necessary setup for getting network info an creating sockets for probes
    u32 *soc_buffer = (u32 *)memalign(SOC_ALIGN, SOC_BUFFERSIZE);
    if (soc_buffer == NULL) {
        print_bottom(logrow, 1, "failed to allocate soc buffer", &bottomscreen);
        return 1;
    }
    if (socInit(soc_buffer, SOC_BUFFERSIZE) != 0) {
        print_bottom(logrow, 1, "failed to initialize soc", &bottomscreen);
        free(soc_buffer);
        return 1;
    }



    while (aptMainLoop()) {
        // Scan all inputs. This should be done once for each frame
		hidScanInput();
        //hidKeysDown returns information about which buttons have been just pressed
        // (and they weren't in the previous frame)
		u32 kDown = hidKeysDown();
        u32 kHeld = hidKeysHeld();
		if (kDown & KEY_START) break; // break in order to return to hbmenu

        // Controls and info
        char title[] = "3DS Host Scan";
        char exit_info[] = "Press START to exit";
        char scan_prompt[] = "Press A to begin scan";
        char interrupt_prompt[] = "Hold B to interrupt scan";
        char table_prompt[] = "Press X to toggle results table";
        char clear_prompt[] = "Press Y to clear top screen";
        char scroll_prompt[] = "Press up/down D-pad to scroll table";
        // char screenshot_prompt[] = "Press SELECT to save screenshot";
        print_bottom(1, 1, title, &bottomscreen);
        print_bottom(2, 1, exit_info, &bottomscreen);
        print_bottom(3, 1, scan_prompt, &bottomscreen);
        print_bottom(4, 1, interrupt_prompt, &bottomscreen);
        print_bottom(5, 1, table_prompt, &bottomscreen);
        print_bottom(6, 1, clear_prompt, &bottomscreen);
        print_bottom(7, 1, scroll_prompt, &bottomscreen);
        // print_bottom(8, 1, screenshot_prompt, &bottomscreen);

        // get network info
        struct network_info net_info;
        if (get_network_info(&net_info) != 0) {
            print_bottom(logrow, 1, "# failed to get network info\n", &bottomscreen);
        }
        if (inet_ntop(AF_INET, &net_info.ip, ip_str, sizeof(ip_str)) == NULL) {
            print_bottom(logrow, 1, "# IP conversion failed\n", &bottomscreen);
        }
        if (inet_ntop(AF_INET, &net_info.netmask, netmask_str, sizeof(netmask_str)) == NULL) {
            print_bottom(logrow, 1, "# NETMASK conversion failed\n", &bottomscreen);
        }
        // range of hosts to search
        uint32_t host_range[2];
        set_host_range(&net_info, host_range);


        // display network info and host range
        struct in_addr tmp_addr = {.s_addr = htonl(host_range[0])}; // temporary struct for printing
        if (inet_ntop(AF_INET, &tmp_addr, host_start_str, sizeof(host_start_str)) == NULL) {
            print_bottom(logrow, 1, "# failed to show starting host \n", &bottomscreen);
        }
        tmp_addr.s_addr = htonl(host_range[1]);
        if (inet_ntop(AF_INET, &tmp_addr, host_end_str, sizeof(host_end_str)) == NULL) {
            print_bottom(logrow, 1, "# failed to show ending host \n", &bottomscreen);
        }
        snprintf(message_bottom, sizeof(message_bottom), "IP: %s\n", ip_str);
        print_bottom(8,1, message_bottom,&bottomscreen);
        snprintf(message_bottom, sizeof(message_bottom), "NETMASK: %s\n", netmask_str);
        print_bottom(9,1, message_bottom,&bottomscreen);
        snprintf(message_bottom, sizeof(message_bottom), "Host start: %s\n", host_start_str);
        print_bottom(10,1, message_bottom,&bottomscreen);
        snprintf(message_bottom, sizeof(message_bottom), "Host end: %s\n", host_end_str);
        print_bottom(11,1, message_bottom,&bottomscreen);

        // targeted test
		// if (kDown & KEY_A) {
        //     int result_pass, result_fail;
        //     result_pass = tcp_probe("10.0.0.40", 8000, 3);
        //     result_fail = tcp_probe("10.0.0.41", 8000, 3);
        //     printf("# result_pass=%d result_fail%d\n", result_pass, result_fail);
        // }
        if (kDown & KEY_Y) {
            consoleSelect(&bottomscreen);
            consoleClear();
            consoleSelect(&topscreen);
            consoleClear();
        }
        // scan hosts
		if (kDown & KEY_A) {
            // allocate results table
            free(result_table.data);
            free(result_table.hosts);
            result_table.data = NULL;
            result_table.hosts = NULL;
            int rows=(int)(host_range[1]-host_range[0]);
            rows++; // add 1 for inclusive end
            result_table.m = rows;
            result_table.n = n_services;
            result_table.data=calloc(result_table.m * result_table.n, sizeof(int));
            result_table.hosts = calloc(result_table.m, sizeof(*result_table.hosts));
            if (result_table.data == NULL || result_table.hosts == NULL) {
                print_bottom(logrow, 1, "# failed to allocate results table memory\n", &bottomscreen);
            }
            int row = 0;
            for (uint32_t i = host_range[0]; i <= host_range[1]; i++) {
                // check for new inputs
                hidScanInput();
                kHeld = hidKeysHeld();
                if ((kHeld & KEY_B) || (interrupt == 1)) {
                    interrupt=1;
                    print_top(logrow, 1, "# scan interrupt signaled\n", &topscreen);
                    break;
                }
                host_query = htonl(i);
                tmp_addr.s_addr = host_query;
                if (inet_ntop(AF_INET, &tmp_addr, host_query_str, sizeof(host_query_str)) == NULL) {
                    print_bottom(logrow, 1, "# failed to show query host \n", &bottomscreen);
                    continue;
                }
                strcpy(result_table.hosts[row], host_query_str);
                // scan ports
                for (int j = 0; j < n_services; j++) {
                    hidScanInput();
                    kHeld = hidKeysHeld();
                    if ((kHeld & KEY_B) || (interrupt == 1)) {
                    print_top(logrow, 1,"# scan interrupt signaled\n", &topscreen);
                        interrupt=1;
                        break;
                    }
                    // retries
                    for (int k = 0; k < retries; k++) {
                        port_query = service_map[j].port;
                        service = service_map[j].name;
                        results[k] = tcp_probe(host_query_str, port_query, &topscreen, logrow);
                    }
                    // check for success
                    result=0;
                    for (int k = 0; k < retries; k++) {
                        result|=results[k];
                    }
                    if (result==1) {
                        // at least one success
                    }
                    snprintf(
                        message_top, sizeof(message_top),
                        "host=%s port=%d service=%s result=%d\n",
                        host_query_str, port_query, service, result
                    );
                    print_top(logrow, 1, message_top, &topscreen);
                    result_table.data[(row*result_table.n) + j] = result;
                }
            row++;
            }
            scan_complete = 1;
            // snprintf(
            //     message_top, sizeof(message_top),
            //     "# PRE-WRITE row=%d host=%s\n",
            //     row, result_table.hosts[row]
            // );
            // print_top(logrow,1, message_top, &topscreen);
            write_table(&result_table, "sdmc:/HostScan/results.tsv", logrow, &topscreen);
        }
        if (kDown & KEY_X) {
            if (scan_complete == 0) {
                consoleSelect(&topscreen);
                consoleClear();
                print_top(1, 1, "No scan results found.\n", &topscreen);
            }
            if (scan_complete == 1) {
                consoleSelect(&topscreen);
                consoleClear();
                row_start = 0;
                row_end = min(row_start + data_rows, result_table.m);
                print_table(row_start, row_end, &result_table, &topscreen);
            }
        }
        // show next page of table rows
        if ((kDown & KEY_DDOWN) && (scan_complete == 1)) {
            consoleSelect(&topscreen);
            consoleClear();
            row_start += data_rows;
            row_end = row_start + data_rows;
            // if start/end out of bounds, show last page
            if ((row_end > result_table.m + 1) || (row_start > result_table.m)) {
                row_end = result_table.m + 1;
                row_start = row_end - data_rows;
            }
            print_table(row_start, row_end, &result_table, &topscreen);
        }
        // show previous page of table rows
        if ((kDown & KEY_DUP) && (scan_complete == 1)) {
            consoleSelect(&topscreen);
            consoleClear();
            row_start -= data_rows;
            row_end = row_start + data_rows;
            // if start/end out of bounds, show first page
            if ((row_start < 0) || (row_end <= row_start)) {
                row_start = 0;
                row_end = row_start + data_rows;
            }
            print_table(row_start, row_end, &result_table, &topscreen);
        }
        // if (kDown & KEY_SELECT) {
        //     save_screenshot(path_screenshot);
        // }
        interrupt=0; // clear interrupt state
		// Flush and swap framebuffers
		gfxFlushBuffers();
		gfxSwapBuffers();
		//Wait for VBlank
		gspWaitForVBlank();
    }
    return 0;
}
