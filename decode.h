#ifndef DECODE_H
#define DECODE_H

#include <stdio.h>
#include "types.h"

/*
 * Structure to store information required for
 * decoding secret data from a stego image.
 * The recovered extension and file size are stored here.
 */

typedef struct _DecodeInfo
{
    /* Stego Image info */
    char *stego_image_fname;
    FILE *fptr_stego_image;
    unsigned int image_capacity;
    unsigned int pixel_data_offset;

    /* Secret File info */
    char extn_secret_file[5];
    char *output_fname;
    FILE *fptr_output;
    unsigned long size_secret_file;

} DecodeInfo;

/* Read and validate Decode args from argv */
Status read_and_validate_decode_args(char *argv[], DecodeInfo *decInfo);

/* Open the stego image and output file */
Status open_decode_files(DecodeInfo *decInfo);

/* Perform the decoding */
Status do_decoding(DecodeInfo *decInfo);

/* Read one hidden byte from 8 image bytes */
Status decode_byte_from_lsb(char *image_buffer, char *data);

/* Read a 32-bit hidden size from 32 image bytes */
Status decode_size_from_lsb(char *image_buffer, unsigned int *size);

/* Read and validate the hidden magic string */
Status decode_magic_string(const char *magic_string, DecodeInfo *decInfo);

/* Decode the hidden extension length */
Status decode_secret_file_extn_size(DecodeInfo *decInfo, unsigned int *size);

/* Decode the hidden file extension */ /*
                                        * File        : decode.h
                                        * Description : Header for the decoding (extracting) part of the project.
                                        *               It declares the DecodeInfo structure, which stores the stego image
                                        *               and recovered secret file details, and the prototypes of all
                                        *               functions implemented in decode.c.
                                        */

#ifndef DECODE_H /* Include guard: prevents double inclusion */
#define DECODE_H

#include <stdio.h> /* FILE type */
#include "types.h" /* Status, OperationType and uint */

/*
 * Structure to store information required for
 * decoding secret data from a stego image.
 * The recovered extension and file size are stored here.
 */

typedef struct _DecodeInfo
{
    /* Stego Image info */
    char *stego_image_fname;        /* Name of the stego .bmp image given by the user */
    FILE *fptr_stego_image;         /* File pointer of the stego image */
    unsigned int image_capacity;    /* Bytes of pixel data available after the BMP header */
    unsigned int pixel_data_offset; /* Offset in the BMP file where pixel data begins */

    /* Secret File info */
    char extn_secret_file[5];       /* Decoded extension (e.g. ".txt") + '\0' */
    char *output_fname;             /* Output file name (user supplied or auto-generated) */
    FILE *fptr_output;              /* File pointer of the decoded output file */
    unsigned long size_secret_file; /* Size of the hidden file in bytes (decoded from image) */

} DecodeInfo;

/* Read and validate Decode args from argv */
Status read_and_validate_decode_args(char *argv[], DecodeInfo *decInfo);

/* Open the stego image and output file */
Status open_decode_files(DecodeInfo *decInfo);

/* Perform the decoding */
Status do_decoding(DecodeInfo *decInfo);

/* Read one hidden byte from 8 image bytes */
Status decode_byte_from_lsb(char *image_buffer, char *data);

/* Read a 32-bit hidden size from 32 image bytes */
Status decode_size_from_lsb(char *image_buffer, unsigned int *size);

/* Read and validate the hidden magic string */
Status decode_magic_string(const char *magic_string, DecodeInfo *decInfo);

/* Decode the hidden extension length */
Status decode_secret_file_extn_size(DecodeInfo *decInfo, unsigned int *size);

/* Decode the hidden file extension */
Status decode_secret_file_extn(DecodeInfo *decInfo, unsigned int size);

/* Decode the hidden secret file size */
Status decode_secret_file_size(DecodeInfo *decInfo, unsigned long *size);

/* Decode the secret file contents */
Status decode_secret_file_data(DecodeInfo *decInfo, unsigned long size);

#endif /* End of include guard */
Status decode_secret_file_extn(DecodeInfo *decInfo, unsigned int size);

/* Decode the hidden secret file size */
Status decode_secret_file_size(DecodeInfo *decInfo, unsigned long *size);

/* Decode the secret file contents */
Status decode_secret_file_data(DecodeInfo *decInfo, unsigned long size);

#endif