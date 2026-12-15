#ifndef DUCK_CONSOLE
#define DUCK_CONSOLE

#include <stdlib.h>
#include <stdio.h>
#include <signal.h>

#ifdef _WIN32
    #define WIN32_LEAN_AND_MEAN
    #include <windows.h>
    #include <io.h>
#else
    #include <sys/ioctl.h>
    #include <unistd.h>
#endif

typedef struct{
    int columns;
    int rows;
} TerminalSize;

int getTerminalSize(TerminalSize *size) {
    if (!size) return 0;

#ifdef _WIN32

    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);

    CONSOLE_SCREEN_BUFFER_INFO info;
    HANDLE output = GetStdHandle(STD_OUTPUT_HANDLE);

    if (!GetConsoleScreenBufferInfo(output, &info))
        return 0;

    size->columns = info.srWindow.Right - info.srWindow.Left + 1;
    size->rows = info.srWindow.Bottom - info.srWindow.Top + 1;

#else
    struct winsize ws;

    if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &ws) == -1)
        return 0;

    size->columns = ws.ws_col;
    size->rows = ws.ws_row;
#endif

    return size->columns > 0 && size->rows > 0;
}

static inline void printError(const char *msg, int shouldExit){
    fprintf(stderr, "%s\n", msg);
    if (shouldExit)
        exit(EXIT_FAILURE);
}

static inline void printLog(const char *msg){
    fprintf(stdout, "[LOG] %s\n", msg);
}

static inline void printWarning(const char *msg){
    fprintf(stderr, "[WARNING] %s\n", msg);
}

// Ctrl+C handler: reset colors, then exit. Uses only write()/_exit() because
// they are safe to call from a signal handler (printf is not).
static inline void duckInterruptHandler(int sig){
    (void)sig;
    static const char reset[] = "\033[0m\n";
#ifdef _WIN32
    if (_write(1, reset, sizeof(reset) - 1) < 0) {}
#else
    if (write(STDOUT_FILENO, reset, sizeof(reset) - 1) < 0) {}
#endif
    _exit(130);
}

// Call once at the start of main: pressing Ctrl+C will reset the terminal colors.
static inline void resetColorsOnCtrlC(void){
    signal(SIGINT, duckInterruptHandler);
}

#endif /* DUCK_CONSOLE */