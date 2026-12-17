/*
 * File        : decode.c
 * Description : Implements LSB image steganography decoding.
 *               It validates the stego image, checks the magic string, then
 *               recovers the extension size, extension, secret file size and
 *               secret file data from the least significant bits of the image
 *               bytes and writes the hidden file to an output file.
 */

#include <stdio.h>  /* File I/O and printf */
#include <stdlib.h> /* General utilities */
#include <string.h> /* strlen, strrchr, strcmp, memcpy */
#include <limits.h> /* Limits (UINT_MAX etc.) */
#include "decode.h" /* DecodeInfo and function prototypes */
#include "common.h" /* MAGIC_STRING */

/*
 * Function : read_and_validate_decode_args
 * Input    : argv - command-line arguments, decInfo - structure to fill
 *            argv[2] = stego .bmp image, argv[3] = optional output file name
 * Output   : e_success if the arguments are valid, otherwise e_failure
 */
/* Read and validate the command-line arguments for decoding. */
Status read_and_validate_decode_args(char *argv[], DecodeInfo *decInfo)
{
    const char *dot; /* Points to the last '.' in the image file name */

    /* Stego image must be given and its extension must be ".bmp" */
    if (!argv[2] ||
        !(dot = strrchr(argv[2], '.')) ||
        strcmp(dot, ".bmp") != 0)
    {
        fprintf(stderr,
                "ERROR: Input stego image must have a .bmp extension.\n");
        return e_failure;
    }

    decInfo->stego_image_fname = argv[2];

    /* Optional output name; when omitted, the decoded extension is used. */
    /* argv[3] is NULL when the user did not supply it */
    decInfo->output_fname = argv[3];

    return e_success;
}

/*
 * Function : open_decode_files
 * Input    : decInfo - holds the stego image file name
 * Output   : e_success if the image is a valid 24-bit BMP and the file pointer
 *            is placed at the start of the pixel data, otherwise e_failure
 */
/* Open the stego image; output is opened after its extension is decoded. */
Status open_decode_files(DecodeInfo *decInfo)
{
    unsigned char header[54]; /* Standard BMP header (14 file + 40 DIB) */

    unsigned int dib_size = 40; /* Size of the DIB header */
    unsigned int bpp = 24;      /* Bits per pixel */
    unsigned int offset = 54;   /* Where pixel data starts in the file */

    long file_size; /* Total size of the BMP file */

    /* Open in binary read mode */
    decInfo->fptr_stego_image =
        fopen(decInfo->stego_image_fname, "rb");

    if (!decInfo->fptr_stego_image)
    {
        perror("fopen stego image");
        return e_failure;
    }

    /* Read the BMP header */
    if (fread(header, 1, sizeof(header),
              decInfo->fptr_stego_image) != sizeof(header))
    {
        return e_failure;
    }

    /* Extract important header fields (BMP uses little-endian) */
    memcpy(&offset, header + 10, 4);   /* Offset 10: pixel data start */
    memcpy(&dib_size, header + 14, 4); /* Offset 14: DIB header size */
    memcpy(&bpp, header + 28, 2);      /* Offset 28: bits per pixel */

    /* Must start with "BM", have a standard DIB header, be 24-bit, and offset >= 54 */
    if (header[0] != 'B' || header[1] != 'M' ||
        dib_size < 40 || bpp != 24 || offset < 54)
    {
        fprintf(stderr,
                "ERROR: Only standard 24-bit BMP images are supported.\n");
        return e_failure;
    }

    /* Go to the end of the file to find its total size */
    if (fseek(decInfo->fptr_stego_image, 0, SEEK_END) != 0)
        return e_failure;

    file_size = ftell(decInfo->fptr_stego_image);

    if (file_size < 0 || (unsigned long)file_size < offset)
        return e_failure;

    /* Bytes available for hidden data = file size minus header bytes */
    decInfo->image_capacity =
        (unsigned int)(file_size - offset);

    decInfo->pixel_data_offset = offset;

    /* Move pointer to the beginning of the image pixel data. */
    if (fseek(decInfo->fptr_stego_image,
              (long)offset, SEEK_SET) != 0)
    {
        return e_failure;
    }

    return e_success;
}

/*
 * Function : decode_byte_from_lsb
 * Input    : image_buffer - 8 image bytes, data - where the decoded byte is stored
 * Output   : e_success; *data holds the byte rebuilt from the 8 LSBs (MSB first)
 */
/* Rebuild one byte using the least-significant bit of eight image bytes. */
Status decode_byte_from_lsb(char *image_buffer, char *data)
{
    int i;
    unsigned char value = 0; /* Byte being rebuilt */

    for (i = 0; i < 8; i++)
    {
        /* Shift left to make room, then add the LSB of the next image byte */
        value = (unsigned char)((value << 1) |
                                ((unsigned char)image_buffer[i] & 1U));
    }

    *data = (char)value;

    return e_success;
}

/*
 * Function : decode_size_from_lsb
 * Input    : image_buffer - 32 image bytes, size - where the decoded number is stored
 * Output   : e_success; *size holds the 32-bit value rebuilt from the 32 LSBs (MSB first)
 */
/* Rebuild a 32-bit unsigned integer from the LSBs of 32 image bytes. */
Status decode_size_from_lsb(char *image_buffer, unsigned int *size)
{
    int i;
    unsigned int value = 0; /* Number being rebuilt */

    for (i = 0; i < 32; i++)
    {
        /* Shift left, then append the LSB of the next image byte */
        value = (value << 1) |
                ((unsigned char)image_buffer[i] & 1U);
    }

    *size = value;

    return e_success;
}

/*
 * Function : decode_magic_string
 * Input    : magic_string - expected identifier ("#*"), decInfo - file pointers
 * Output   : e_success if every decoded character matches, otherwise e_failure
 */
/* Verify that the image contains the expected magic string (#*). */
Status decode_magic_string(const char *magic_string, DecodeInfo *decInfo)
{
    char buffer[8]; /* 8 image bytes = 1 hidden character */
    char decoded;   /* Character rebuilt from the LSBs */
    size_t i;

    for (i = 0; i < strlen(magic_string); i++)
    {
        /* Read 8 image bytes */
        if (fread(buffer, 1, sizeof(buffer),
                  decInfo->fptr_stego_image) != sizeof(buffer))
        {
            return e_failure;
        }

        /* Decode one character and compare it with the expected one */
        if (decode_byte_from_lsb(buffer, &decoded) != e_success ||
            decoded != magic_string[i])
        {
            fprintf(stderr,
                    "ERROR: Magic string not found. This may not be a stego image.\n");
            return e_failure;
        }
    }

    return e_success;
}

/*
 * Function : decode_secret_file_extn_size
 * Input    : decInfo - file pointers, size - where the extension length is stored
 * Output   : e_success if the 32-bit extension length was decoded
 */
/* Decode the number of characters in the stored extension. */
Status decode_secret_file_extn_size(
    DecodeInfo *decInfo, unsigned int *size)
{
    char buffer[32]; /* 32 image bytes = one 32-bit number */

    /* Read 32 image bytes */
    if (fread(buffer, 1, sizeof(buffer),
              decInfo->fptr_stego_image) != sizeof(buffer))
    {
        return e_failure;
    }

    /* Rebuild the number from their LSBs */
    return decode_size_from_lsb(buffer, size);
}

/*
 * Function : decode_secret_file_extn
 * Input    : decInfo - file pointers and extension buffer, size - extension length
 * Output   : e_success if the extension (starting with '.') was decoded and stored
 */
/* Decode the extension, for example .txt or .c. */
Status decode_secret_file_extn(DecodeInfo *decInfo, unsigned int size)
{
    unsigned int i;
    char buffer[8]; /* 8 image bytes = 1 extension character */

    /* Size must be 1..4 so it fits in extn_secret_file[5] with the '\0' */
    if (size == 0 || size >= sizeof(decInfo->extn_secret_file))
    {
        fprintf(stderr, "ERROR: Invalid hidden file extension size.\n");
        return e_failure;
    }

    for (i = 0; i < size; i++)
    {
        /* Read 8 image bytes */
        if (fread(buffer, 1, sizeof(buffer),
                  decInfo->fptr_stego_image) != sizeof(buffer))
        {
            return e_failure;
        }

        /* Decode one extension character straight into the structure */
        if (decode_byte_from_lsb(
                buffer, &decInfo->extn_secret_file[i]) != e_success)
        {
            return e_failure;
        }
    }

    /* Terminate the string */
    decInfo->extn_secret_file[size] = '\0';

    /* A valid extension always starts with a dot */
    if (decInfo->extn_secret_file[0] != '.')
        return e_failure;

    return e_success;
}

/*
 * Function : decode_secret_file_size
 * Input    : decInfo - file pointers, size - where the file size is stored
 * Output   : e_success if the 32-bit secret file size was decoded
 */
/* Decode the number of bytes in the original secret file. */
Status decode_secret_file_size(
    DecodeInfo *decInfo, unsigned long *size)
{
    char buffer[32];           /* 32 image bytes = one 32-bit number */
    unsigned int decoded_size; /* Size rebuilt from the LSBs */

    /* Read 32 image bytes */
    if (fread(buffer, 1, sizeof(buffer),
              decInfo->fptr_stego_image) != sizeof(buffer))
    {
        return e_failure;
    }

    if (decode_size_from_lsb(buffer, &decoded_size) != e_success)
        return e_failure;

    /* Return the size to the caller and also keep it in the structure */
    *size = decoded_size;
    decInfo->size_secret_file = decoded_size;

    return e_success;
}

/*
 * Function : decode_secret_file_data
 * Input    : decInfo - file pointers, size - number of secret bytes to recover
 * Output   : e_success if all bytes were decoded and written to the output file
 */
/* Write each recovered byte to the output file. */
Status decode_secret_file_data(DecodeInfo *decInfo, unsigned long size)
{
    unsigned long i;
    char buffer[8]; /* 8 image bytes = 1 secret byte */
    char data;      /* Byte rebuilt from the LSBs */

    /* Each secret byte needs 8 image bytes, so size cannot exceed capacity / 8 */
    if (size > (unsigned long)(decInfo->image_capacity / 8U))
    {
        fprintf(stderr,
                "ERROR: Hidden file size exceeds the image capacity.\n");
        return e_failure;
    }

    for (i = 0; i < size; i++)
    {
        /* Read 8 image bytes */
        if (fread(buffer, 1, sizeof(buffer),
                  decInfo->fptr_stego_image) != sizeof(buffer))
        {
            return e_failure;
        }

        /* Rebuild one secret byte */
        if (decode_byte_from_lsb(buffer, &data) != e_success)
            return e_failure;

        /* Write it to the output file */
        if (fwrite(&data, 1, 1, decInfo->fptr_output) != 1)
            return e_failure;
    }

    return e_success;
}

/*
 * Function : do_decoding
 * Input    : decInfo - validated decoding information
 * Output   : e_success if the hidden file was recovered, otherwise e_failure
 * Flow     : open image -> magic string -> extension size -> extension ->
 *            file size -> open output -> file data
 */
/* Coordinate the full decoding process and close all opened files. */
Status do_decoding(DecodeInfo *decInfo)
{
    Status result = e_failure; /* Assume failure until every step succeeds */

    unsigned int extn_size = 0;    /* Length of the hidden extension */
    unsigned long secret_size = 0; /* Size of the hidden file in bytes */

    char generated_name[256]; /* Used when the user gives no output name */

    /* Open and validate the stego image */
    if (open_decode_files(decInfo) != e_success)
    {
        fprintf(stderr, "ERROR: Unable to read the stego image.\n");
        goto cleanup;
    }

    /* Step 1: Decode and verify the magic string. */
    if (decode_magic_string(MAGIC_STRING, decInfo) != e_success)
        goto cleanup;

    /* Step 2: Decode the extension size. */
    if (decode_secret_file_extn_size(decInfo, &extn_size) != e_success)
        goto cleanup;

    /* Step 3: Decode the extension. */
    if (decode_secret_file_extn(decInfo, extn_size) != e_success)
        goto cleanup;

    /* Step 4: Decode the original secret file size. */
    if (decode_secret_file_size(decInfo, &secret_size) != e_success)
        goto cleanup;
    printf("DEBUG: Decoded secret size = %lu\n", secret_size);

    /* Step 5: Open the output file. */
    if (decInfo->output_fname != NULL)
    {
        /* User supplied an output name */
        decInfo->fptr_output = fopen(decInfo->output_fname, "wb");
    }
    else
    {
        /* Build the default name "decoded" + extension, e.g. decoded.txt */
        if (snprintf(generated_name, sizeof(generated_name),
                     "decoded%s", decInfo->extn_secret_file) >= (int)sizeof(generated_name))
        {
            goto cleanup;
        }

        decInfo->output_fname = generated_name;
        decInfo->fptr_output = fopen(decInfo->output_fname, "wb");
    }

    if (!decInfo->fptr_output)
    {
        perror("fopen decoded output");
        goto cleanup;
    }

    /* Step 6: Check that the hidden file size is reasonable. */
    if (secret_size > (unsigned long)(decInfo->image_capacity / 8U))
    {
        fprintf(stderr, "ERROR: Invalid hidden file size.\n");
        goto cleanup;
    }

    /* Step 7: Decode and save the secret data. */
    if (decode_secret_file_data(decInfo, secret_size) != e_success)
        goto cleanup;

    printf("INFO: Decoding completed successfully.\n");
    printf("INFO: Output file: %s\n", decInfo->output_fname);

    result = e_success;

/* Single exit point: always close every opened file, on success or failure */
cleanup:
    if (decInfo->fptr_output)
    {
        fclose(decInfo->fptr_output);
        decInfo->fptr_output = NULL;
    }

    if (decInfo->fptr_stego_image)
    {
        fclose(decInfo->fptr_stego_image);
        decInfo->fptr_stego_image = NULL;
    }

    return result;
}