havel: src/*.c include/havel.h
	gcc -Wall -Wextra -g -D_GNU_SOURCE -Iinclude src/*.c -o havel

clean:
	rm -f havel