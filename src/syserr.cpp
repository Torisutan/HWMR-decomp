#include <stdlib.h>

/* Whether the original had this macro is a guess; the plain assignment compiles differently. */
#define CRASH(p) do { *(p) = '*'; } while (0)

extern "C" void SystemError(char module, int number);

/* Stop the game. The message is built for the debugger; then a write to address 0 ends the program. */
// FUNCTION: HOTWHEELS 0x00427c30
void SystemError(char module, int number)
{
    char message[63] = "SystemError | - |";
    char *crash = 0;

    message[12] = module;
    _itoa(number, &message[16], 10);
    CRASH(crash);
}
