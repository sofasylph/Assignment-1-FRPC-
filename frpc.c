/*
frpc.c - File-Aware Reverse Polish Calculator

    This program reads Reverse Polish Notation (RPN) expressions and computes their results. It can
read from standard inputor from a file. It can write to standard output or to a file.

 */

#include <ctype.h>  // isdigit
#include <fcntl.h>  // open, O_RDONLY, O_WRONLY, O_CREAT, etc.
#include <math.h>   // sin, cos, log, pow, etc.
#include <stdio.h>  // snprintf, fprintf
#include <stdlib.h> // atof, exit, etc.
#include <string.h> // strtok, strcmp, strcpy, etc.
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h> // read, write, close

// RPN Stack Declarations

// we'll allow up to 1000 items on our RPN stack.
#define MAX_STACK_CAPACITY 1000

// 'static' so they're only visible within this .c file.
static double stack[MAX_STACK_CAPACITY];
static int stack_index = 0; // Points to the next free slot in the stack

// we'll keep a global error flag/message that we can set
// whenever an error (like "stack underflow" or "division by zero") occurs.
static int g_errorFlag = 0;
static char g_errorMessage[256] = "";

// push() - places a value on top of the stack

void push(double val) {
    if (stack_index < MAX_STACK_CAPACITY) {
        // if there's space, store the value and increment stack_index.
        stack[stack_index++] = val;
    } else {
        // if we exceed capacity, set an error.
        g_errorFlag = 1;
        strcpy(g_errorMessage, "Stack overflow");
    }
}

// pop() - removes the top value from the stack and returns it

double pop() {
    if (stack_index > 0) {
        // Decrement first, then return the newly 'top' value.
        return stack[--stack_index];
    } else {
        // If we try to pop from an empty stack, that's an error.
        g_errorFlag = 1;
        strcpy(g_errorMessage, "Stack underflow");
        return 0.0;
    }
}

// process_token() - interprets a single token (e.g., "3", "+", "sin")

static void process_token(const char *token) {
    // if we've already set an error on a previous token,
    // we don't process further tokens from this line.
    if (g_errorFlag)
        return;

    // 1) check if it's a numeric literal (including negative, e.g. "-3.14").
    //    we do a simple check: either it's a digit or
    //    it's '-' followed by a digit.
    if ((isdigit(token[0])) || (token[0] == '-' && isdigit(token[1]))) {
        // convert the token to a double and push it on the stack.
        double value = atof(token);
        push(value);
    }
    // 2) otherwise, check if it's one of our known operators/functions.
    else if (strcmp(token, "+") == 0) {
        // '+' requires two operands from the stack.
        if (stack_index >= 2) {
            double b = pop();
            double a = pop();
            push(a + b);
        } else {
            g_errorFlag = 1;
            strcpy(g_errorMessage, "Not enough operands for '+'");
        }
    } else if (strcmp(token, "-") == 0) {
        // '-' also requires two operands.
        if (stack_index >= 2) {
            double b = pop();
            double a = pop();
            push(a - b);
        } else {
            g_errorFlag = 1;
            strcpy(g_errorMessage, "Not enough operands for '-'");
        }
    } else if (strcmp(token, "*") == 0) {
        // '*' requires two operands.
        if (stack_index >= 2) {
            double b = pop();
            double a = pop();
            push(a * b);
        } else {
            g_errorFlag = 1;
            strcpy(g_errorMessage, "Not enough operands for '*'");
        }
    } else if (strcmp(token, "/") == 0) {
        // '/' requires two operands, and we must check for division by zero.
        if (stack_index >= 2) {
            double b = pop();
            double a = pop();
            if (b == 0.0) {
                g_errorFlag = 1;
                strcpy(g_errorMessage, "Division by zero");
            } else {
                push(a / b);
            }
        } else {
            g_errorFlag = 1;
            strcpy(g_errorMessage, "Not enough operands for '/'");
        }
    } else if (strcmp(token, "sin") == 0) {
        // 'sin' requires one operand (the angle in radians).
        if (stack_index >= 1) {
            double a = pop();
            push(sin(a));
        } else {
            g_errorFlag = 1;
            strcpy(g_errorMessage, "Not enough operands for 'sin'");
        }
    } else if (strcmp(token, "cos") == 0) {
        // 'cos' requires one operand (the angle in radians).
        if (stack_index >= 1) {
            double a = pop();
            push(cos(a));
        } else {
            g_errorFlag = 1;
            strcpy(g_errorMessage, "Not enough operands for 'cos'");
        }
    } else if (strcmp(token, "tan") == 0) {
        // 'tan' requires one operand.
        if (stack_index >= 1) {
            double a = pop();
            push(tan(a));
        } else {
            g_errorFlag = 1;
            strcpy(g_errorMessage, "Not enough operands for 'tan'");
        }
    } else if (strcmp(token, "exp") == 0) {
        // 'exp' => e^x, requires one operand.
        if (stack_index >= 1) {
            double a = pop();
            push(exp(a));
        } else {
            g_errorFlag = 1;
            strcpy(g_errorMessage, "Not enough operands for 'exp'");
        }
    } else if (strcmp(token, "ln") == 0) {
        // 'ln' => natural log. Must be > 0.
        if (stack_index >= 1) {
            double a = pop();
            if (a <= 0.0) {
                g_errorFlag = 1;
                strcpy(g_errorMessage, "Logarithm of non-positive number");
            } else {
                push(log(a));
            }
        } else {
            g_errorFlag = 1;
            strcpy(g_errorMessage, "Not enough operands for 'ln'");
        }
    } else if (strcmp(token, "log") == 0) {
        // 'log' => base-10 log, also requires a > 0.
        if (stack_index >= 1) {
            double a = pop();
            if (a <= 0.0) {
                g_errorFlag = 1;
                strcpy(g_errorMessage, "Logarithm of non-positive number");
            } else {
                push(log10(a));
            }
        } else {
            g_errorFlag = 1;
            strcpy(g_errorMessage, "Not enough operands for 'log'");
        }
    } else if (strcmp(token, "pow") == 0) {
        // 'pow' => a^b. Needs two operands: base a, exponent b.
        if (stack_index >= 2) {
            double b = pop();
            double a = pop();
            push(pow(a, b));
        } else {
            g_errorFlag = 1;
            strcpy(g_errorMessage, "Not enough operands for 'pow'");
        }
    } else {
        // if none of the known commands match, it's an error.
        g_errorFlag = 1;
        snprintf(g_errorMessage, sizeof(g_errorMessage), "Unknown command '%s'", token);
    }
}

// evaluate_line() - given one entire line of input,
//                   tokenize it, process each token,
//                   and produce an ANSWER or ERROR string.

static void evaluate_line(const char *line, char *outResult, size_t outSize) {
    // before evaluating a new line, reset the stack and error flags.
    stack_index = 0;
    g_errorFlag = 0;
    g_errorMessage[0] = '\0';

    // we need a local copy of 'line' for strtok (because strtok modifies strings).
    char buffer[1024];
    // use strncpy to prevent buffer overflow if line is huge.
    strncpy(buffer, line, sizeof(buffer));
    // manually ensure null termination.
    buffer[sizeof(buffer) - 1] = '\0';

    // tokenize the copied line on spaces, tabs, or newlines
    char *token = strtok(buffer, " \t\r\n");
    while (token) {
        process_token(token);
        token = strtok(NULL, " \t\r\n");
    }

    // after processing all tokens, check if an error occurred.
    if (g_errorFlag) {
        // Format "ERROR: <message>\n" into outResult.
        snprintf(outResult, outSize, "ERROR: %s\n", g_errorMessage);
        return;
    }

    // if there's no error, but the stack is empty, there's no result to show.
    if (stack_index == 0) {
        snprintf(outResult, outSize, "ERROR: No result available\n");
        return;
    }

    // otherwise, we show the top of the stack with 3 decimal places.
    double finalVal = stack[stack_index - 1];
    snprintf(outResult, outSize, "ANSWER: %.3f\n", finalVal);
}

// main() - entry point. Parses -i/-o arguments, then reads
//          lines from fd_in, evaluates them, writes to fd_out.

int main(int argc, char *argv[]) {
    // 1) default to using stdin (fd=0) and stdout (fd=1).
    int fd_in = STDIN_FILENO;
    int fd_out = STDOUT_FILENO;

    // 2) parse command-line arguments for -i / -o flags
    //    e.g. ./frpc -i input.txt -o output.txt
    for (int i = 1; i < argc; i++) {
        if ((strcmp(argv[i], "-i") == 0) && (i + 1 < argc)) {
            // if we see "-i" then open the next argument as a file for reading.
            fd_in = open(argv[i + 1], O_RDONLY);
            if (fd_in < 0) {
                // if we can't open then print an error message to stderr and exit.
                dprintf(STDERR_FILENO, "Error: Cannot open input file '%s'\n", argv[i + 1]);
                return 1;
            }
            i++; // skip the filename in the loop
        } else if ((strcmp(argv[i], "-o") == 0) && (i + 1 < argc)) {
            // if we see "-o", open the next argument as a file for writing.
            // O_WRONLY => write only
            // O_CREAT => create if doesn't exist
            // O_TRUNC => truncate if it does exist
            // 0666 => read/write permissions
            fd_out = open(argv[i + 1], O_WRONLY | O_CREAT | O_TRUNC, 0666);
            if (fd_out < 0) {
                dprintf(STDERR_FILENO, "Error: Cannot open output file '%s'\n", argv[i + 1]);
                return 1;
            }
            i++; // skip the filename
        } else {
            // if the argument doesn't match -i or -o properly,
            // print usage and exit.
            dprintf(STDERR_FILENO, "Usage: %s [-i inFile] [-o outFile]\n", argv[0]);
            return 1;
        }
    }

    // 3) we now read from fd_in in chunks, break them into lines,
    //    evaluate each line, then write results to fd_out.
    const size_t BUF_SIZE = 4096;
    char readBuf[BUF_SIZE]; // temporary buffer for reading chunks
    char lineBuf[2048];     // accumulate one line at a time
    int linePos = 0;        // current length of data in lineBuf

    // we'll read until read() returns 0 (EOF) or negative (error).
    ssize_t bytesRead;
    while ((bytesRead = read(fd_in, readBuf, BUF_SIZE)) > 0) {
        // process each byte in the chunk
        for (ssize_t i = 0; i < bytesRead; i++) {
            char c = readBuf[i];
            if (c == '\n') {
                // if we hit a newline, we have a full expression line.
                lineBuf[linePos] = '\0'; // Null-terminate

                // first, write the raw expression to fd_out
                {
                    char tempOut[2200];
                    int len = snprintf(tempOut, sizeof(tempOut), "%s\n", lineBuf);
                    write(fd_out, tempOut, len);
                }

                // evaluate the expression
                char resultBuf[256];
                evaluate_line(lineBuf, resultBuf, sizeof(resultBuf));

                // write the result ("ANSWER: ..." or "ERROR: ...")
                {
                    int len = (int)strlen(resultBuf);
                    write(fd_out, resultBuf, len);
                }

                // reset for the next line
                linePos = 0;
            } else {
                // if itss not newline, accumulate the character
                // into lineBuf until we see a newline or we overflow lineBuf.
                if (linePos < (int)(sizeof(lineBuf) - 1)) {
                    lineBuf[linePos++] = c;
                }
                // else we ignore additional characters if line is too long.
            }
        }
    }

    // if we reach end of file (or end of input) but lineBuf is still
    // holding some data (i.e., the file didn't end with a newline),
    // we treat that as one more line to evaluate.
    if (linePos > 0) {
        lineBuf[linePos] = '\0';

        // write the original expression
        {
            char tempOut[2200];
            int len = snprintf(tempOut, sizeof(tempOut), "%s\n", lineBuf);
            write(fd_out, tempOut, len);
        }

        // evaluate the leftover line
        char resultBuf[256];
        evaluate_line(lineBuf, resultBuf, sizeof(resultBuf));

        // write the final result
        {
            int len = (int)strlen(resultBuf);
            write(fd_out, resultBuf, len);
        }
    }

    // 4) close file descriptors if they're not stdin/stdout
    if (fd_in != STDIN_FILENO) {
        close(fd_in);
    }
    if (fd_out != STDOUT_FILENO) {
        close(fd_out);
    }

    // return 0 = success!
    return 0;
}
