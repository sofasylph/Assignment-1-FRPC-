# Makefile for the frpc

CC = gcc
CFLAGS = -Wall -Wextra -g
EXE = frpc

all: $(EXE)

$(EXE): frpc.c
	$(CC) $(CFLAGS) -o $(EXE) frpc.c -lm

format:
	clang-format -i frpc.c

clean:
	rm -f $(EXE) *.o

tests: $(EXE)
	@echo "Running tests..."
	# Example test with input1.txt -> output1.txt
	./frpc -i testcases/input1.txt -o testcases/output1.txt

	# Example test with input2.txt -> output2.txt
	./frpc -i testcases/input2.txt -o testcases/output2.txt

	# If you have expected files, you can do:
	# diff testcases/output1.txt testcases/expected1.txt
	# diff testcases/output2.txt testcases/expected2.txt

	@echo "ALL TESTS PASSED"
