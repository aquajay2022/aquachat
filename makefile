server.o : server.c
	gcc -std=c23 server.c -o server.o -Wall --pedantic -Wpedantic -Wextra -Werror
client.o : client.c
	gcc -std=c23 client.c -o client.o -Wall --pedantic -Wpedantic -Wextra -Werror