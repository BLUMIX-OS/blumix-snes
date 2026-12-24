#ifndef DEFS_H
#define DEFS_H

#include <stdint.h>

enum {
    /**
     * Returns a zero value.
     * This is used to indicate that no instruction is being sent.
     * Or, it can be used to indicate that the instruction has been processed 
     * successfully.
     */
    ZERO = 0x0000U,

    /**
     * Indicates that the system is still processing the request.
     */
    WAIT = 0x0001U,

    /**
     * Request statements, such as REQ_ARG, REQ_STDIN, and REQ_STDOUT, 
     * are used to request additional information from the one sending the 
     * instruction, or to request that the one who received the instruction send 
     * additional information back to the sender.
     */
    REQ_ARG = 0x0002U,
    REQ_STDIN = 0x0003U,
    REQ_STDOUT = 0x0004U,

    /**
     * Indicates that the instruction is a raw instruction.
     * This is used to indicate that the instruction is not a standard instruction, 
     * but rather a raw instruction that should be processed as-is.
     * 
     * A RAW instruction send information in the format:
     * 
     * 0xF0XX where XX is the data to be sent. The data can be any value from 0x00 
     * to 0xFF. (uint8_t)
     * 
     * The 0x00-0xFF range is used to represent ASCII characters with extended 8 bit
     * range: CP437 (OEM / DOS), for border characters, box drawing characters, 
     * and other symbols.
     */
    RAW = 0xF000U,


    // ...
    ERROR = 0xFFFFU,
};

typedef uint16_t Instruction_t;
typedef uint8_t Data_t;

#endif
