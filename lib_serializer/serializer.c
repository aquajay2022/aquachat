#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#define MAX_UINT_CHARS 10 //10 Bytes is the most you'd need to represent an uint32 in text, "4294967295" - 10 digits.
#define MAX_USER_SIZE 20
#define MAX_MESSAGE_SIZE 1024

typedef struct message_t{
    char username[MAX_USER_SIZE];
    char message[MAX_MESSAGE_SIZE];
    uint32_t flags;
} message_t;

void serialize(char* stream, size_t stream_size, struct message_t message){
    if (stream_size < MAX_MESSAGE_SIZE + MAX_USER_SIZE + MAX_UINT_CHARS){
        printf("serialize(): stream not big enough!\n");
        return;
    }
    int offset = 0;
    if (snprintf(stream, sizeof(message.username), "%s", message.username) == -1){
        printf("snprintf() failed!\n");
        return;
    }
    offset += (int)sizeof(message.username);
    if (snprintf(stream+offset, sizeof(message.message), "%s", message.message) == -1){
        printf("snprintf() failed!\n");
        return;
    }
    offset += (int)sizeof(message.message);
    if (snprintf(stream+offset, MAX_UINT_CHARS, "%u", message.flags) == -1){
        printf("snprintf() failed!\n");
        return;
    }
    return;
}

void deserialize(char* stream, size_t stream_size, struct message_t* message){
    if (stream_size < MAX_MESSAGE_SIZE + MAX_USER_SIZE + MAX_UINT_CHARS){
        printf("deserialize(): stream is not big enough!\n");
        return;
    }
    int offset = 0;
    if (snprintf(message->username, sizeof(message->username), "%s", stream) == -1){
        printf("snprintf() failed!\n");
        return;
    }
    offset += (int)sizeof(message->username);
    if (snprintf(message->message, sizeof(message->message), "%s", stream+offset) == -1){
        printf("snprintf() failed!\n");
        return;
    }
    offset += (int)sizeof(message->message);
    message->flags = atoi(stream+offset); //not checking the retval for now
    return;
}