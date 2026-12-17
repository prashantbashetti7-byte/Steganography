/*
 * File        : encode.h
 * Description : Header for the encoding (hiding) part of the project.
 *               It declares the EncodeInfo structure, which stores the source
 *               image, secret file and stego image details, and the prototypes of
 *               all functions implemented in encode.c.
 */

#ifndef ENCODE_H /* Include guard: prevents double inclusion */
#define ENCODE_H

#include <stdio.h> /* FILE type */

#include "types.h" // Contains user defined types

/*
 * Structure to store information required for
 * encoding secret file to source Image
 * Info about output and intermediate data is
 * also stored
 */

typedef struct _EncodeInfo
{
    /* Source Image info */
    char *src_image_fname; /* Name of the source (cover) .bmp image */
    FILE *fptr_src_image;  /* File pointer of the source image */
    uint image_capacity;   /* Number of pixel-data bytes available to hide data in */

    /* Secret File Info */
    char *secret_fname;       /* Name of the secret file to hide */
    FILE *fptr_secret;        /* File pointer of the secret file */
    char extn_secret_file[5]; /* Secret file extension (e.g. ".txt") + '\0' => max 4 chars with dot */
    char secret_data[100];    /* Scratch buffer for secret data (not used by the current code) */
    long size_secret_file;    /* Size of the secret file in bytes */

    /* Stego Image Info */
    char *stego_image_fname; /* Name of the output stego image */
    FILE *fptr_stego_image;  /* File pointer of the stego image */

} EncodeInfo;

/* Encoding function prototype */

/* Read and validate Encode args from argv */
Status read_and_validate_encode_args(char *argv[], EncodeInfo *encInfo);

/* Perform the encoding */
Status do_encoding(EncodeInfo *encInfo);

/* Get File pointers for i/p and o/p files */
Status open_files(EncodeInfo *encInfo);

/* check capacity */
Status check_capacity(EncodeInfo *encInfo);

/* Get image size */
uint get_image_size_for_bmp(FILE *fptr_image);

/* Get file size */
uint get_file_size(FILE *fptr);

/* Copy bmp image header */
Status copy_bmp_header(FILE *fptr_src_image, FILE *fptr_dest_image);

/* Store Magic String */
Status encode_magic_string(const char *magic_string, EncodeInfo *encInfo);

/*Encode extension size*/
Status encode_secret_file_extn_size(int size, EncodeInfo *encInfo);

/* Encode secret file extenstion */
Status encode_secret_file_extn(const char *file_extn, EncodeInfo *encInfo);

/* Encode secret file size */
Status encode_secret_file_size(long file_size, EncodeInfo *encInfo);

/* Encode secret file data*/
Status encode_secret_file_data(EncodeInfo *encInfo);

/* Encode a byte into LSB of image data array */
Status encode_byte_to_lsb(char data, char *image_buffer);

// Encode a size to lsb
Status encode_size_to_lsb(int size, char *imageBuffer);

/* Copy remaining image bytes from src to stego image after encoding */
Status copy_remaining_img_data(FILE *fptr_src, FILE *fptr_dest);

#endif /* End of include guard */