CC = cc -std=c99 -Wall -Wextra
CFLAGS = -O3
LDLIBS = -lm

PROGRAMS = exercise1 \
           exercise2 \
           exercise3

all: $(PROGRAMS)

permutations.o: permutations.c permutations.h
	$(CC) $(CFLAGS) -c permutations.c

search.o: search.c search.h permutations.h
	$(CC) $(CFLAGS) -c search.c

gen.o: gen.c gen.h
	$(CC) $(CFLAGS) -c gen.c

times.o: times.c times.h search.h permutations.h gen.h
	$(CC) $(CFLAGS) -c times.c

exercise1: exercise1.c search.o permutations.o gen.o
	$(CC) $(CFLAGS) -o $@ exercise1.c search.o permutations.o gen.o $(LDLIBS)

exercise2: exercise2.c search.o permutations.o gen.o
	$(CC) $(CFLAGS) -o $@ exercise2.c search.o permutations.o gen.o $(LDLIBS)

exercise3: exercise3.c times.o search.o permutations.o gen.o
	$(CC) $(CFLAGS) -o $@ exercise3.c times.o search.o permutations.o gen.o $(LDLIBS)

exercise1_test:
	@echo Running exercise1
	@./exercise1 --keys 7 --max 10 --generator potential

exercise2_test:
	@echo Running exercise2
	@./exercise2 --size 100 --key 8 --generator gaussian --order sorted --method linear

exercise3_test:
	@echo Running exercise3
	@./exercise3 --min-size 2 --max-size 10 --size_incr 3 --n_perms 5 --n_keys 9 --generator gaussian --order sorted --method binary --output hola.txt
clean:
	rm -f *.o $(PROGRAMS)