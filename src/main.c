#define PRINT_CHAR "▀" // "█" "▀"

#define BYTESIZE_PER_TERMINAL_CELL 41

#include <stdlib.h>
#include <stdio.h>
#include <stdint.h>

#include "duck_console.h"

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#define STB_IMAGE_RESIZE_IMPLEMENTATION
#include "stb_image_resize2.h"

#ifdef _WIN32
    #define WIN32_LEAN_AND_MEAN
    #include <windows.h>
#else
    #include <sys/ioctl.h>
    #include <unistd.h>
#endif

typedef struct{
    unsigned char red;
    unsigned char green;
    unsigned char blue;
} Color;

typedef struct {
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

int main(int argc, char *argv[]) {

    // Reset terminal colors if the user presses Ctrl+C
    resetColorsOnCtrlC();

    if (argc != 2) {
        printError("Please follow proper syntax: .\\Img2Terminal <filepath>", 1);
    }

    TerminalSize terminal;
    const char *inputImgPath = argv[1];
    int width, height, channels;

    if (!getTerminalSize(&terminal)) {
        printError("Could not determine terminal size.", 1);
    }

    unsigned char *imageBuffer = stbi_load(
        inputImgPath,
        &width,
        &height,
        &channels,
        3
    );

    if (!imageBuffer) {
        fprintf(stderr, "Failed to load image: %s\n", inputImgPath);
        printError(stbi_failure_reason(), 1);
    }

    printLog("Image & Terminal loaded successfully!");

    #ifdef _DEBUG
        printf("Path: %s\n", inputImgPath);
        printf("Width: %d\n", width);
        printf("Height: %d\n", height);
        printf("Original channels: %d\n", channels);
        printf("Loaded channels: 3 (RGB)\n");

        printf("Terminal Size: %dx%d\n", terminal.rows, terminal.columns);
    #endif

    // Approximate terminal character width / height.
    // Adjust this if your terminal font has different proportions.
    float charAspectRatio = 0.5f;

    // Each character cell holds 2 vertical pixels (half block), so one
    // pixel's height / width = 1 / (2 * charAspectRatio). It is 1.0 (square)
    // when charAspectRatio is 0.5.
    float pixelAspect = 1.0f / (2.0f * charAspectRatio);

    int maxWidth = terminal.columns;
    int maxHeight = (terminal.rows - 1) * 2; // keep one row free for the prompt

    float scaleX = (float)maxWidth / width;
    float scaleY = (float)(maxHeight * pixelAspect) / height;

    float scale = scaleX < scaleY ? scaleX : scaleY;

    int resizedWidth = (int)(width * scale);
    int resizedHeight = (int)(height * scale / pixelAspect);

    if (resizedWidth < 1) resizedWidth = 1;
    if (resizedHeight < 2) resizedHeight = 2;

    // Half-block rendering works best with an even image height.
    resizedHeight -= resizedHeight % 2;

    int spaceWidth = (terminal.columns - resizedWidth) / 2;

    unsigned char *resizedImageBuffer = stbir_resize_uint8_srgb(
        imageBuffer,
        width,
        height,
        0,              // Automatic input stride
        NULL,           // Allocate output buffer
        resizedWidth,
        resizedHeight,
        0,              // Automatic output stride
        STBIR_RGB
    );

    if (!resizedImageBuffer) { printError("Image resizing failed.", 1); }
    stbi_image_free(imageBuffer);

    size_t bufferSize = (size_t)(resizedHeight / 2) * (spaceWidth + (size_t)resizedWidth * BYTESIZE_PER_TERMINAL_CELL + 5) + 1;
    unsigned char* writeBuffer = malloc(bufferSize);

    if(!writeBuffer) { printError("Error Allocating Buffer Space", 1); }

    unsigned char *ptr = writeBuffer;

    printf("\033[2J\033[H");
    for(int y = 0; y < resizedHeight; y += 2){
        for(int i = 0; i < spaceWidth; i++){ *ptr++ = ' '; }
        for(int x = 0; x < resizedWidth; x++){  

            int topIndex = (y * resizedWidth + x) * 3;
            int bottomIndex = ((y + 1) * resizedWidth + x) * 3;

            Color topPixel = {
                .red = resizedImageBuffer[topIndex],
                .green = resizedImageBuffer[topIndex + 1],
                .blue = resizedImageBuffer[topIndex + 2],
            };
            Color bottomPixel = {
                .red = resizedImageBuffer[bottomIndex],
                .green = resizedImageBuffer[bottomIndex + 1],
                .blue = resizedImageBuffer[bottomIndex + 2],
            };
            
            // Foreground = top pixel, background = bottom pixel
            ptr += sprintf((char*)ptr, "\033[38;2;%03d;%03d;%03dm\033[48;2;%03d;%03d;%03dm%s",
                   topPixel.red, topPixel.green, topPixel.blue,
                   bottomPixel.red, bottomPixel.green, bottomPixel.blue,
                   PRINT_CHAR);
        }
        ptr += sprintf((char*)ptr, "\033[0m\n");
    }
    free(resizedImageBuffer);
    *ptr = '\0';
    printf("\033[2J\033[H%s\033[0m", writeBuffer);
    fflush(stdout);

    free(writeBuffer);
    
    return EXIT_SUCCESS;
}