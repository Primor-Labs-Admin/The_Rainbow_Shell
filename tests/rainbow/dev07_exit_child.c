/* Exercise the native game's actual embedded pause/quit loop without ROM data. */
#include "ct_abalone_embed.h"
#include <time.h>
static void wait_ms(uint32_t ms){struct timespec t={ms/1000,(long)(ms%1000)*1000000L};nanosleep(&t,0);}
int main(void){CtEmbedInput in={0};if(!CtEmbedEnabled()||!CtEmbedAlive())return 3;return CtEmbedWaitResume(&in,wait_ms)?0:4;}
