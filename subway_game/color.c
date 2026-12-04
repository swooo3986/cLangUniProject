/* color.c - 터미널 색상 */
#include "color.h"

#ifdef _WIN32
#include <windows.h>
#endif

int g_color = 1;

//enable ANSI escape codes on Windows console (Windows 10 or later)
void color_init(void)
{
#ifdef _WIN32
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode;
    //exception handling: old console that cannot show colors -> turn colors off
    if (h == INVALID_HANDLE_VALUE || !GetConsoleMode(h, &mode) ||
        !SetConsoleMode(h, mode | 0x0004 /* ENABLE_VIRTUAL_TERMINAL_PROCESSING */))
        g_color = 0;
#endif
}

//return color code only when colors are on
//code: ANSI color code
//return: code or empty string
const char *col(const char *code)
{
    return g_color ? code : "";
}

//color of each line (cycled when there are many lines)
//line: line index
//return: ANSI color code (empty string if colors are off)
const char *line_color(int line)
{
    static const char *colors[] = {
        "\033[1;32m", "\033[1;94m", "\033[1;33m", "\033[1;35m", "\033[1;36m"
    };
    return col(colors[line % 5]);
}
