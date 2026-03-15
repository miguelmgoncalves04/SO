CC = gcc
CFLAGS = -Wall -g -Wextra -pedantic -Iinclude -I/usr/include/glib-2.0 -I/usr/lib/x86_64-linux-gnu/glib-2.0/include 
CFLAGS = -Wall -g -O3 -Wextra -Wno-unused-result -Wno-stringop-truncation -pedantic -Iinclude -I/usr/include/glib-2.0 -I/usr/lib/x86_64-linux-gnu/glib-2.0/include 
LDFLAGS =
all: folders dserver dclient

dserver: bin/dserver

dclient: bin/dclient

folders:
	@mkdir -p src include obj bin tmp

bin/dserver: obj/dserver.o obj/backend.o obj/utils.o obj/cache.o
	$(CC) $(LDFLAGS) $^ -o $@

bin/dclient: obj/dclient.o obj/utils.o obj/cache.o
	$(CC) $(LDFLAGS) $^ -o $@

obj/%.o: src/%.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f obj/* tmp/* bin/dclient bin/dserver

cleanDados:
	rm -f database/dados