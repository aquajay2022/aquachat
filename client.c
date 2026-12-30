#include <stdio.h>
#include <stdint.h>
#include <sys/socket.h>
#include <errno.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <pthread.h>
#include <string.h>
#include "lib_serializer/serializer.h"

#define SERVER_EXIT 42069

typedef struct info_struct{
    int sockfd;
    struct sockaddr_in sockaddr;
    pthread_t thr_read_send;
    pthread_t thr_recv_print;
} info_struct;

void ipv4_sockaddr_in_setup(struct sockaddr_in* ptr_to_struct, const char* addr, uint16_t port) {
    ptr_to_struct->sin_family = AF_INET;
    ptr_to_struct->sin_port = htons(port);

    int pton_dbg = inet_pton(AF_INET, addr, &ptr_to_struct->sin_addr.s_addr);
    if (pton_dbg != 1) {
        if (pton_dbg == 0) {
            printf("invalid address\n");
            return;
        }
        printf("(ipv4_sockaddr_setup) errno for inet_pton() %s\n", strerror(errno));
        return;
    }
    return;
}

int ipv4_sock_setup(const void* ptr_to_struct, socklen_t sockaddr_size) {
    int sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock == -1) {
        printf("errno for socket() %s\n", strerror(errno));
        return -1;
    }
    int connect_status = connect(sock, ptr_to_struct, sockaddr_size);
    if (connect_status == -1) {
        printf("errno for connect() %s\n", strerror(errno));
        return -1;
    }
    return sock;
}

int config(struct sockaddr_in sockaddr, struct info_struct* info, char* IP, uint16_t port){
    info = memset(info, 0, sizeof(&info));
    ipv4_sockaddr_in_setup(&sockaddr, IP, port);
    int sock = ipv4_sock_setup(&sockaddr, (socklen_t)sizeof(sockaddr));
    if (sock == -1){
        return -1;
    }
    info->sockfd = sock;
    info->sockaddr = sockaddr;
    return 0;
}

void quit(struct info_struct* info){
    int detach_read_send = pthread_detach(info->thr_read_send);
    if (detach_read_send != 0){
        printf("pthread_detach error code %s\n", strerror(detach_read_send));
    }
    int read_send_cancel = pthread_cancel(info->thr_read_send);
    if (read_send_cancel != 0){
        printf("pthread_cancel() error code: %i\n", read_send_cancel);
    }
    int read_send_join = pthread_join(info->thr_read_send, NULL);
    if (read_send_join != 0){
        printf("pthread_join() error code: %i\n", read_send_join);
    }
    return;
}

void cleanup(struct info_struct* info){
    printf("Canceling thread and closing sockets!");
    int read_send_cancel = pthread_cancel(info->thr_read_send);
    if (read_send_cancel != 0){
        printf("pthread_cancel() error code: %i\n", read_send_cancel);
    }
    int read_send_join = pthread_join(info->thr_read_send, NULL);
    if (read_send_join != 0){
        printf("pthread_join() error code: %i\n", read_send_join);
    }
    int recv_print_cancel = pthread_cancel(info->thr_recv_print);
    if (recv_print_cancel != 0){
        printf("pthread_cancel() error code: %i\n", recv_print_cancel);
    }
    int recv_print_join = pthread_join(info->thr_recv_print, NULL);
    if (recv_print_join != 0){
        printf("pthread_join() error code: %i\n", recv_print_join);
    }
    if (close(info->sockfd) == -1){
        printf("exit(): close() errno: %s\n", strerror(errno));
    }
    printf("Disconnected!\n");
    return;
}

void get_username(struct message_t* message){
    char username_input[MAX_USERNAME_SIZE+1];
    memset(username_input, 0, sizeof(username_input));
    getchar(); //get rid of the \n floating around in stdin
    printf("Input your username (max 20 characters): ");
    if (fgets((char* restrict)&username_input, sizeof(username_input), stdin) == NULL){
        printf("fgets() errno (couldn't get username): %s\n", strerror(errno));
        return;
    }
    int len = strlen(username_input);
    *(username_input + len - 1) = 0; //removes the newline from the username_input string
    strcpy(message->username, username_input);
    return;
}

void* read_send(void* struct_ptr){
    struct info_struct *info = struct_ptr;
    struct message_t message;
    char buffer[MAX_MESSAGE_SIZE+MAX_USERNAME_SIZE+MAX_UINT_CHARS];
    memset(buffer, 0, sizeof(buffer));
    memset(&message, 0, sizeof(message));
    get_username(&message);
    printf("type /dc to disconnect!\n");
    while (1){
        message.flags = 69;
        fgets((char* restrict)&message.message, sizeof(message.message), stdin);
        if (strncmp(message.message, "/dc", strlen("/dc")) == 0){
            return info;
        }
        serialize(buffer, sizeof(buffer), message);
        ssize_t sent_stuff = send(info->sockfd, buffer, sizeof(buffer), 0);
        if (sent_stuff == -1){
            printf("send() errno %s\n", strerror(errno));
            return nullptr;
        }
    }
    return info;
}

void* recv_print(void* struct_ptr){
    struct info_struct *info = struct_ptr;
    struct message_t message;
    memset(&message, 0, sizeof(message));
    char buffer[MAX_MESSAGE_SIZE+MAX_USERNAME_SIZE+MAX_UINT_CHARS];
    while (message.flags != SERVER_EXIT){
        if (recv(info->sockfd, buffer, sizeof(buffer), 0) == -1){
            return nullptr;
        }
        deserialize(buffer, sizeof(buffer), &message);
        printf("%s: %s", message.username, message.message);
    }
    printf("Server has exited!\n");
    quit(info);
    return info;
}

int all_init(struct info_struct* info){
    pthread_t thr_read_send, thr_recv_print;
    int thread1 = pthread_create(&thr_read_send, NULL, &read_send, info);
    if(thread1 != 0){
        printf("pthread_create() return value (thread1): %i\n", thread1);
        return -1;
    }
    int thread2 = pthread_create(&thr_recv_print, NULL, &recv_print, info);
    if (thread2 != 0){
        printf("pthread_create() return value (thread2): %i\n", thread2);
        return -1;
    }
    info->thr_read_send = thr_read_send;
    info->thr_recv_print = thr_recv_print;
    int join_read_send = pthread_join(thr_read_send, NULL);
    if (join_read_send != 0){
        printf("pthread_join() error code %i\n", join_read_send);
        return -1;
    }
    cleanup(info);
    return 0;
}

int main(void){
    char IP[13];
    uint16_t port;
    printf("Enter the IP to connect to: ");
    scanf("%s", IP);
    printf("Enter the port: ");
    scanf("%hu", &port);

    struct sockaddr_in sockaddr;
    struct info_struct info;
    if (config(sockaddr, &info, IP, port) == -1){
        printf("config() failed\n");
        return -1;
    }

    if(all_init(&info) == -1){
        printf("all_init() failed\n");
        return -1;
    }
    return 0;

}#include <stdio.h>
#include <stdint.h>
#include <sys/socket.h>
#include <errno.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <pthread.h>
#include <string.h>
#include "lib_serializer/serializer.h"

#define SERVER_EXIT 42069

typedef struct info_struct{
    int sockfd;
    struct sockaddr_in sockaddr;
    pthread_t thr_read_send;
    pthread_t thr_recv_print;
} info_struct;

void ipv4_sockaddr_in_setup(struct sockaddr_in* ptr_to_struct, const char* addr, uint16_t port) {
    ptr_to_struct->sin_family = AF_INET;
    ptr_to_struct->sin_port = htons(port);

    int pton_dbg = inet_pton(AF_INET, addr, &ptr_to_struct->sin_addr.s_addr);
    if (pton_dbg != 1) {
        if (pton_dbg == 0) {
            printf("invalid address\n");
            return;
        }
        printf("(ipv4_sockaddr_setup) errno for inet_pton() %s\n", strerror(errno));
        errno = 0;
        return;
    }
    return;
}

int ipv4_sock_setup(const void* ptr_to_struct, socklen_t sockaddr_size) {
    int sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock == -1) {
        printf("errno for socket() %s\n", strerror(errno));
        errno = 0;
        return -1;
    }
    int connect_status = connect(sock, ptr_to_struct, sockaddr_size);
    if (connect_status == -1) {
        printf("errno for connect() %s\n", strerror(errno));
        errno = 0;
        return -1;
    }
    return sock;
}

int config(struct sockaddr_in sockaddr, struct info_struct* info, char* IP, uint16_t port){
    info = memset(info, 0, sizeof(&info));
    ipv4_sockaddr_in_setup(&sockaddr, IP, port);
    int sock = ipv4_sock_setup(&sockaddr, (socklen_t)sizeof(sockaddr));
    if (sock == -1){
        return -1;
    }
    info->sockfd = sock;
    info->sockaddr = sockaddr;
    return 0;
}

void quit(struct info_struct* info){
    int detach_read_send = pthread_detach(info->thr_read_send);
    if (detach_read_send != 0){
        printf("pthread_detach error code %s\n", strerror(detach_read_send));
    }
    int read_send_cancel = pthread_cancel(info->thr_read_send);
    if (read_send_cancel != 0){
        printf("pthread_cancel() error code: %i\n", read_send_cancel);
    }
    int read_send_join = pthread_join(info->thr_read_send, NULL);
    if (read_send_join != 0){
        printf("pthread_join() error code: %i\n", read_send_join);
    }
    return;
}

void cleanup(struct info_struct* info){
    printf("Canceling thread and closing sockets!");
    int read_send_cancel = pthread_cancel(info->thr_read_send);
    if (read_send_cancel != 0){
        printf("pthread_cancel() error code: %i\n", read_send_cancel);
    }
    int read_send_join = pthread_join(info->thr_read_send, NULL);
    if (read_send_join != 0){
        printf("pthread_join() error code: %i\n", read_send_join);
    }
    int recv_print_cancel = pthread_cancel(info->thr_recv_print);
    if (recv_print_cancel != 0){
        printf("pthread_cancel() error code: %i\n", recv_print_cancel);
    }
    int recv_print_join = pthread_join(info->thr_recv_print, NULL);
    if (recv_print_join != 0){
        printf("pthread_join() error code: %i\n", recv_print_join);
    }
    if (close(info->sockfd) == -1){
        printf("exit(): close() errno: %s\n", strerror(errno));
    }
    printf("Disconnected!\n");
    return;
}

void get_username(struct message_t* message){
    char username_input[MAX_USERNAME_SIZE+1];
    memset(username_input, 0, sizeof(username_input));
    getchar(); //get rid of the \n floating around in stdin
    printf("Input your username (max 20 characters): ");
    if (fgets((char* restrict)&username_input, sizeof(username_input), stdin) == NULL){
        printf("fgets() errno (couldn't get username): %s\n", strerror(errno));
        return;
    }
    int len = strlen(username_input);
    *(username_input + len - 1) = 0; //removes the newline from the username_input string
    strcpy(message->username, username_input);
    return;
}

void* read_send(void* struct_ptr){
    struct info_struct *info = struct_ptr;
    struct message_t message;
    char buffer[MAX_MESSAGE_SIZE+MAX_USERNAME_SIZE+MAX_UINT_CHARS];
    memset(buffer, 0, sizeof(buffer));
    memset(&message, 0, sizeof(message));
    get_username(&message);
    printf("type /dc to disconnect!\n");
    while (1){
        message.flags = 69;
        fgets((char* restrict)&message.message, sizeof(message.message), stdin);
        if (strncmp(message.message, "/dc", strlen("/dc")) == 0){
            return info;
        }
        serialize(buffer, sizeof(buffer), message);
        ssize_t sent_stuff = send(info->sockfd, buffer, sizeof(buffer), 0);
        if (sent_stuff == -1){
            printf("send() errno %s\n", strerror(errno));
            return nullptr;
        }
    }
    return info;
}

void* recv_print(void* struct_ptr){
    struct info_struct *info = struct_ptr;
    struct message_t message;
    memset(&message, 0, sizeof(message));
    char buffer[MAX_MESSAGE_SIZE+MAX_USERNAME_SIZE+MAX_UINT_CHARS];
    while (message.flags != SERVER_EXIT){
        if (recv(info->sockfd, buffer, sizeof(buffer), 0) == -1){
            return nullptr;
        }
        deserialize(buffer, sizeof(buffer), &message);
        printf("%s: %s", message.username, message.message);
    }
    printf("Server has exited!\n");
    quit(info);
    return info;
}

int all_init(struct info_struct* info){
    pthread_t thr_read_send, thr_recv_print;
    int thread1 = pthread_create(&thr_read_send, NULL, &read_send, info);
    if(thread1 != 0){
        printf("pthread_create() return value (thread1): %i\n", thread1);
        return -1;
    }
    int thread2 = pthread_create(&thr_recv_print, NULL, &recv_print, info);
    if (thread2 != 0){
        printf("pthread_create() return value (thread2): %i\n", thread2);
        return -1;
    }
    info->thr_read_send = thr_read_send;
    info->thr_recv_print = thr_recv_print;
    int join_read_send = pthread_join(thr_read_send, NULL);
    if (join_read_send != 0){
        printf("pthread_join() error code %i\n", join_read_send);
        return -1;
    }
    cleanup(info);
    return 0;
}

int main(void){
    errno = 0;
    char IP[13];
    uint16_t port;
    printf("Enter the IP to connect to: ");
    scanf("%s", IP);
    printf("Enter the port: ");
    scanf("%hu", &port);

    struct sockaddr_in sockaddr;
    struct info_struct info;
    if (config(sockaddr, &info, IP, port) == -1){
        printf("config() failed\n");
        return -1;
    }

    if(all_init(&info) == -1){
        printf("all_init() failed\n");
        return -1;
    }
    return 0;

}
