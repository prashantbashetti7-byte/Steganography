/*
Name : Prashant Vilas Bashetti.
Register no. : 26018_284
start date : 20/10/2026
end date : 29/10/2026
Project name : Steganography
*/

/*
 * File        : main.c
 * Description : Entry point of the Steganography project.
 *               It reads the command-line option, then calls the encoding
 *               (-e) or decoding (-d) routines and reports success or failure.
 *               Encode : ./a.out -e <source.bmp> <secret_file> [output.bmp]
 *               Decode : ./a.out -d <stego.bmp> [output_file]
 */

#include <stdio.h>  /* printf, fprintf */
#include <string.h> /* strcmp */
#include "encode.h" /* EncodeInfo and encoding functions */
#include "decode.h" /* DecodeInfo and decoding functions */
#include "types.h"  /* Status and OperationType */

/* Decide whether the user asked for encode (-e), decode (-d) or something else */
OperationType check_operation_type(char *);

/*
 * Entry point of the program.
 * Encoding : ./a.out -e <source.bmp> <secret_file> [output.bmp]
 * Decoding : ./a.out -d <stego.bmp> [output_file]
 * Returns 0 on success and 1 on any error.
 */
int main(int argc, char *argv[]) // .aout -e <source_file> <secret_data_file> <optional>
{
    OperationType operation; /* Holds the operation requested by the user */

    /* At least the operation flag (-e / -d) must be given */
    if (argc < 2)
    {
        fprintf(stderr, "Usage:\n  %s -e <source.bmp> <secret_file> [output.bmp]\n  %s -d <stego.bmp> [output_file]\n", argv[0], argv[0]);
        return 1;
    }

    /* Identify the operation from argv[1] */
    operation = check_operation_type(argv[1]);

    // step 1 -> check check_operation_type(argv[1]) is returning e_encode or not
    if (operation == e_encode)
    {
        // yes -> EncodeInfo encInfo;
        EncodeInfo encInfo = {0}; /* Zero-initialise so all pointers start as NULL */

        // check read_and_validate_encode_args(argv, &encInfo) is returning e_success or e_failure
        /* Encoding needs 4 or 5 arguments, and the file names/extensions must be valid */
        if (argc < 4 || argc > 5 || read_and_validate_encode_args(argv, &encInfo) != e_success)
        {
            fprintf(stderr, "ERROR: Invalid encoding arguments.\n");
            fprintf(stderr, "Usage: %s -e <source.bmp> <secret_file> [output.bmp]\n", argv[0]);
            return 1;
        }

        // failure -> print error msg and stop
        // success -> print success msg
        printf("INFO: Encoding arguments validated.\n");

        // check do_encoding(&encInfo) is returning e_success or e_failure
        /* Run the complete encoding process */
        if (do_encoding(&encInfo) != e_success)
        {
            // failure -> print error msg and stop
            fprintf(stderr, "ERROR: Encoding failed.\n");
            return 1;
        }

        // success -> print success msg and stop
        printf("SUCCESS: Secret file encoded into %s\n", encInfo.stego_image_fname);
        return 0;
    }
    else if (operation == e_decode)
    {
        DecodeInfo decInfo = {0}; /* Zero-initialise so output_fname is NULL when not given */

        /* Decoding needs 3 or 4 arguments, and the stego image must be a valid .bmp name */
        if (argc < 3 || argc > 4 ||
            read_and_validate_decode_args(argv, &decInfo) != e_success)
        {
            fprintf(stderr, "ERROR: Invalid decoding arguments.\n");
            fprintf(stderr, "Usage: %s -d <stego.bmp> [output_file]\n", argv[0]);
            return 1;
        }

        /* Run the complete decoding process */
        if (do_decoding(&decInfo) != e_success)
        {
            fprintf(stderr, "ERROR: Decoding failed.\n");
            return 1;
        }

        return 0;
    }
    else
    {
        /* Neither -e nor -d was given */
        fprintf(stderr, "ERROR: Unsupported operation '%s'. Use -e or -d.\n", argv[1]);
        return 1;
    }
}

/*
 * Function : check_operation_type
 * Input    : symbol - command-line option string (argv[1])
 * Output   : e_encode for "-e", e_decode for "-d", otherwise e_unsupported
 */
OperationType check_operation_type(char *symbol)
{
    // step 1 -> check symbol is -e or not
    if (symbol != NULL && strcmp(symbol, "-e") == 0)
        // yes -> return e_encode
        return e_encode;

    // step 2 -> check symbol is -d or not
    if (symbol != NULL && strcmp(symbol, "-d") == 0)
        // yes -> return e_decode
        return e_decode;

    // return e_unsupported
    return e_unsupported;
}