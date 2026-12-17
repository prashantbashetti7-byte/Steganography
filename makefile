OBJ:= $(patsubst %.c, %.o, $(wildcard *.c))
Steg: $(OBJ)
	gcc -o $@ $^
clean:
	rm *.o Steg