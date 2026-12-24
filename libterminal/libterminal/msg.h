#ifndef MSG_H
#define MSG_H

#include <libterminal/defs.h>

#define send_raw(data) (send(RAW | (Data_t)(data)))

Instruction_t send(Instruction_t instruction);

#endif

