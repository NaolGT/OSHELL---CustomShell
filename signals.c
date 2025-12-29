#include "oshell.h"
#include <signal.h>

void setup_signals(void) {
    signal(SIGINT, SIG_IGN);
}
