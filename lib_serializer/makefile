serializer.o : serializer.c
	mkdir -p bin/static
	gcc -std=c23 -c serializer.c -o bin/static/serializer.o -Wall --pedantic -Wpedantic -Wextra -Werror
lib_serializer : serializer.o
	ar rcs bin/static/lib_serializer.a bin/static/serializer.o
