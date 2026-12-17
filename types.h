/*
 * File        : types.h
 * Description : Common user-defined types used throughout the project.
 *               - uint          : short alias for unsigned int
 *               - Status        : e_failure / e_success, returned by most functions
 *               - OperationType : e_encode / e_decode / e_unsupported, chosen from
 *                                 the command-line option (-e or -d)
 */

#ifndef TYPES_H /* Include guard: prevents double inclusion */
#define TYPES_H

#include <string.h> /* String functions (strlen, strcpy, memcpy, ...) used across the project */

/* User defined types */
/* Short alias for unsigned int, used for sizes and capacities */
typedef unsigned int uint;

/* Status will be used in fn. return type */
/* Every function returns e_success (1) or e_failure (0) so callers can check the result */
typedef enum
{
    e_failure, /* Operation failed (value 0) */
    e_success  /* Operation succeeded (value 1) */
} Status;

/* Operation selected by the user from the command line (-e or -d) */
typedef enum
{
    e_encode,     /* -e : hide a secret file inside an image */
    e_decode,     /* -d : extract a hidden file from a stego image */
    e_unsupported /* Anything else */
} OperationType;

#endif
/* End of include guard */