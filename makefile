server.o : server.c
	gcc -std=c23 server.c -o server.o -Wall --pedantic -Wpedantic -Wextra -Werror
client.o : client.c
	gcc -std=c23 client.c -o client.o -Wall --pedantic -Wpedantic -Wextra -Werror
serializer.o : serializer.c
	mkdir -p lib_serializer/bin/static
	gcc -std=c23 -c serializer.c -o lib_serializer/bin/static/serializer.o -Wall --pedantic -Wpedantic -Wextra -Werror
lib_serializer : serializer.o
	ar rcs lib_serializer/bin/static/lib_serializer.a lib_serializer/bin/static/serializer.o
