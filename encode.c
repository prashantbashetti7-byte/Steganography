/*
 * File        : encode.c
 * Description : Implements LSB image steganography encoding.
 *               It validates the command-line arguments, opens the files, checks
 *               that the 24-bit BMP image has enough capacity, then hides the
 *               magic string, extension size, extension, secret file size and
 *               secret file data in the least significant bits of the image bytes.
 *               The BMP header and remaining image bytes are copied unchanged into
 *               the output stego image.
 */

#include <stdio.h>  /* File I/O and printf */
#include <string.h> /* strlen, strcpy, strrchr, memcpy */
#include <limits.h> /* UINT_MAX for overflow checks */
#include "encode.h" /* EncodeInfo and function prototypes */
#include "types.h"  /* Status, uint */
#include "common.h" /* MAGIC_STRING */

/* Function Definitions */

/* Get image size
 * Input: Image file ptr
 * Output: width * height * bytes per pixel (3 in our case)
 * Description: In BMP Image, width is stored in offset 18,
 * and height after that. size is 4 bytes
 */
uint get_image_size_for_bmp(FILE *fptr_image)
{
    uint width = 0, height = 0; /* Image dimensions in pixels */

    /* Read width and height from the BMP header. */
    /* Seek to offset 18 (width), then read 4 bytes width and the next 4 bytes height */
    if (fseek(fptr_image, 18, SEEK_SET) != 0 ||
        fread(&width, sizeof(width), 1, fptr_image) != 1 ||
        fread(&height, sizeof(height), 1, fptr_image) != 1)
        return 0;

    printf("width = %u\n", width);
    printf("height = %u\n", height);

    /* Guard against unsigned overflow in width * height * 3 */
    if (height > 0 && width > UINT_MAX / height / 3U)
        return 0;

    /* 3 bytes per pixel (R, G, B) in a 24-bit BMP */
    return width * height * 3U;
}

/*
 * Function : get_file_size
 * Input    : fptr - open file pointer
 * Output   : size of the file in bytes, or 0 on error / if too large
 * Note     : the original file position is restored before returning
 */
uint get_file_size(FILE *fptr)
{
    long current = ftell(fptr); /* Remember the current position */
    long size;

    /* Jump to the end to find the total size */
    if (fseek(fptr, 0, SEEK_END) != 0)
        return 0;

    size = ftell(fptr);

    /* Restore the earlier position */
    if (current >= 0)
        fseek(fptr, current, SEEK_SET);

    /* Reject negative sizes and sizes that do not fit in 32 bits */
    if (size < 0 || (unsigned long)size > UINT_MAX)
        return 0;

    return (uint)size;
}

/*
 * Get File pointers for i/p and o/p files
 * Inputs: Src Image file, Secret file and
 * Stego Image file
 * Output: FILE pointer for above files
 * Return Value: e_success or e_failure, on file errors
 */

/*
 * Function : read_and_validate_encode_args
 * Input    : argv - command-line arguments, encInfo - structure to fill
 *            argv[2] = source .bmp, argv[3] = secret file, argv[4] = optional output .bmp
 * Output   : e_success if all arguments are valid, otherwise e_failure
 */
Status read_and_validate_encode_args(char *argv[], EncodeInfo *encInfo)
{
    const char *dot; /* Points to the last '.' in a file name */
    size_t ext_len;  /* Length of the secret file extension including the dot */

    /* Source image must exist as an argument and end with ".bmp" */
    if (!argv[2] || !(dot = strrchr(argv[2], '.')) || strcmp(dot, ".bmp") != 0)
    {
        return e_failure;
    }

    encInfo->src_image_fname = argv[2];

    /* Secret file name must be present and not empty */
    if (!argv[3] || argv[3][0] == '\0')
        return e_failure;

    encInfo->secret_fname = argv[3];

    /* Find the extension of the secret file */
    dot = strrchr(argv[3], '.');

    /* Must have a dot, not at the very start, and something after it */
    if (!dot || dot == argv[3] || dot[1] == '\0')
        return e_failure;

    ext_len = strlen(dot);

    /* extn_secret_file[5] can hold at most 4 characters + '\0' */
    if (ext_len > sizeof(encInfo->extn_secret_file) - 1)
    {
        fprintf(stderr, "ERROR: Secret file extension must be at most 4 characters including dot.\n");
        return e_failure;
    }

    /* Store the extension (e.g. ".txt") to hide it in the image later */
    strcpy(encInfo->extn_secret_file, dot);

    /* Optional output file name */
    if (argv[4] != NULL)
    {
        const char *out_dot = strrchr(argv[4], '.');

        /* Output file must also be a .bmp */
        if (!out_dot || strcmp(out_dot, ".bmp") != 0)
            return e_failure;

        encInfo->stego_image_fname = argv[4];
    }
    else
    {
        /* Default output name when the user gives none */
        encInfo->stego_image_fname = "stego.bmp";
    }

    return e_success;
}

/*
 * Function : open_files
 * Input    : encInfo - holds the three file names
 * Output   : e_success if source image, secret file and stego image were opened,
 *            otherwise e_failure (already opened files are closed)
 */
Status open_files(EncodeInfo *encInfo)
{
    /* Src Image file */
    encInfo->fptr_src_image = fopen(encInfo->src_image_fname, "rb");

    /* Do Error handling */
    if (encInfo->fptr_src_image == NULL)
    {
        perror("fopen source image");
        fprintf(stderr, "ERROR: Unable to open file %s\n",
                encInfo->src_image_fname);
        return e_failure;
    }

    /* Secret file */
    encInfo->fptr_secret = fopen(encInfo->secret_fname, "rb");

    /* Do Error handling */
    if (encInfo->fptr_secret == NULL)
    {
        perror("fopen secret file");
        fprintf(stderr, "ERROR: Unable to open file %s\n", encInfo->secret_fname);

        /* Close the file opened earlier to avoid a leak */
        fclose(encInfo->fptr_src_image);
        encInfo->fptr_src_image = NULL;

        return e_failure;
    }

    /* Stego Image file */
    encInfo->fptr_stego_image = fopen(encInfo->stego_image_fname, "wb");

    /* Do Error handling */
    if (encInfo->fptr_stego_image == NULL)
    {
        perror("fopen output image");
        fprintf(stderr, "ERROR: Unable to open file %s\n", encInfo->stego_image_fname);

        /* Close the files opened earlier to avoid leaks */
        fclose(encInfo->fptr_src_image);
        fclose(encInfo->fptr_secret);

        encInfo->fptr_src_image = NULL;
        encInfo->fptr_secret = NULL;

        return e_failure;
    }

    /* No failure return e_success */
    return e_success;
}

/*
 * Function : check_capacity
 * Input    : encInfo - source image and secret file must already be open
 * Output   : e_success if the image is a valid 24-bit BMP and is large enough
 *            to hold all the data to be hidden, otherwise e_failure
 */
Status check_capacity(EncodeInfo *encInfo)
{
    unsigned long long required; /* Image bytes needed to hide everything */
    long image_size;             /* Total size of the BMP file */
    unsigned char header[54];    /* Standard BMP header (14 file + 40 DIB) */

    unsigned int pixel_offset = 54; /* Where pixel data starts in the file */
    unsigned int dib_size = 40;     /* Size of the DIB header */
    unsigned int bpp = 24;          /* Bits per pixel */

    /* step 1 -> get image capacity */
    encInfo->image_capacity = get_image_size_for_bmp(encInfo->fptr_src_image);

    /* step 2 -> get secret file size */
    encInfo->size_secret_file = (long)get_file_size(encInfo->fptr_secret);

    /* 0 means the BMP header could not be read or the size overflowed */
    if (encInfo->image_capacity == 0)
        return e_failure;

    /* Go back to the start so the full header can be read */
    rewind(encInfo->fptr_src_image);

    if (fread(header, 1, sizeof(header), encInfo->fptr_src_image) != sizeof(header))
    {
        return e_failure;
    }

    /* Extract important header fields (BMP uses little-endian) */
    memcpy(&pixel_offset, header + 10, 4); /* Offset 10: pixel data start */
    memcpy(&dib_size, header + 14, 4);     /* Offset 14: DIB header size */
    memcpy(&bpp, header + 28, 2);          /* Offset 28: bits per pixel */

    /* Must start with "BM", have a standard DIB header, be 24-bit, and offset >= 54 */
    if (header[0] != 'B' || header[1] != 'M' || dib_size < 40 || bpp != 24 || pixel_offset < 54)
    {
        fprintf(stderr, "ERROR: Only standard 24-bit BMP images are supported.\n");
        return e_failure;
    }

    /* Find the real file size */
    if (fseek(encInfo->fptr_src_image, 0, SEEK_END) != 0)
        return e_failure;

    image_size = ftell(encInfo->fptr_src_image);

    if (image_size < 0 || (unsigned long)image_size < pixel_offset)
    {
        return e_failure;
    }

    /* Use actual available bytes after the BMP pixel-data offset. */
    encInfo->image_capacity = (uint)(image_size - (long)pixel_offset);

    /*
     * Each encoded bit uses one image byte.
     * Required image bytes:
     * Magic string       = 2 * 8
     * Extension size     = 4 * 8
     * Extension          = extension length * 8
     * Secret file size   = 4 * 8
     * Secret data        = file size * 8
     */
    required = 16ULL + 32ULL +
               (unsigned long long)strlen(encInfo->extn_secret_file) * 8ULL + 32ULL +
               (unsigned long long)encInfo->size_secret_file * 8ULL;

    /* Not enough room in the image to hide the secret file */
    if (required > encInfo->image_capacity)
    {
        fprintf(stderr,
                "ERROR: Image capacity is insufficient. Need %llu bytes of pixel data, have %u bytes.\n",
                required, encInfo->image_capacity);
        return e_failure;
    }

    /* Reset both file positions before the actual encoding starts */
    rewind(encInfo->fptr_secret);
    rewind(encInfo->fptr_src_image);

    return e_success;
}

/*
 * Function : copy_bmp_header
 * Input    : fptr_src_image - source image, fptr_dest_image - stego image
 * Output   : e_success if the whole header (up to the pixel data) was copied
 * Note     : the header is copied unchanged because only pixel bytes are modified
 */
Status copy_bmp_header(FILE *fptr_src_image, FILE *fptr_dest_image)
{
    /* step 1 -> rewind source file pointer */
    unsigned char header[54];
    unsigned int pixel_offset = 54; /* Start of pixel data, read from the header */

    rewind(fptr_src_image);

    /* step 2 -> read 54 bytes from source file */
    if (fread(header, 1, sizeof(header), fptr_src_image) != sizeof(header))
        return e_failure;

    memcpy(&pixel_offset, header + 10, 4); /* Offset 10 holds the pixel data offset */

    /* step 3 -> write 54 bytes to dest file */
    if (fwrite(header, 1, sizeof(header), fptr_dest_image) != sizeof(header))
        return e_failure;

    /* Copy any additional BMP header/metadata bytes before pixel data. */
    if (pixel_offset > sizeof(header))
    {
        unsigned char ch;
        unsigned int remaining = pixel_offset - (unsigned int)sizeof(header); /* Extra bytes to copy */

        while (remaining--)
        {
            if (fread(&ch, 1, 1, fptr_src_image) != 1 ||
                fwrite(&ch, 1, 1, fptr_dest_image) != 1)
            {
                return e_failure;
            }
        }
    }

    /* return e_success */
    return e_success;
}

/*
 * Function : encode_byte_to_lsb
 * Input    : data - one byte to hide, image_buffer - 8 image bytes
 * Output   : the 8 bits of data (MSB first) are stored in the LSB of the 8 image bytes
 */
Status encode_byte_to_lsb(char data, char *image_buffer)
{
    int i;
    unsigned char value = (unsigned char)data; /* Use unsigned to avoid sign problems when shifting */

    /* Repeat for 8 bits */
    for (i = 0; i < 8; i++)
    {
        /* Extract bit from data */
        /* Bit 7 first, then 6, 5, ... down to bit 0 */
        unsigned char bit =
            (unsigned char)((value >> (7 - i)) & 1U);

        /* Clear LSB and insert data bit */
        /* & 0xFE clears the LSB, | bit writes the data bit */
        image_buffer[i] =
            (char)(((unsigned char)image_buffer[i] & 0xFEU) | bit);
    }

    return e_success;
}

/*
 * Function : encode_size_to_lsb
 * Input    : size - 32-bit number to hide, imageBuffer - 32 image bytes
 * Output   : the 32 bits of size (MSB first) are stored in the LSB of the 32 image bytes
 */
Status encode_size_to_lsb(int size, char *imageBuffer)
{
    int i;
    unsigned int value = (unsigned int)size; /* Unsigned so shifts are well defined */

    /* Encode 32 bits of the size */
    for (i = 0; i < 32; i++)
    {
        /* Take bit 31 first, then 30, ... down to bit 0 */
        unsigned char bit =
            (unsigned char)((value >> (31 - i)) & 1U);

        /* Clear LSB of the image byte and put the size bit there */
        imageBuffer[i] =
            (char)(((unsigned char)imageBuffer[i] & 0xFEU) | bit);
    }

    return e_success;
}

/*
 * Function : encode_magic_string
 * Input    : magic_string - identifier to hide ("#*"), encInfo - file pointers
 * Output   : e_success if every character was encoded and written to the stego image
 */
Status encode_magic_string(const char *magic_string, EncodeInfo *encInfo)
{
    char buffer[8]; /* 8 image bytes = room for 1 character */
    size_t i;

    for (i = 0; i < strlen(magic_string); i++)
    {
        /* Read 8 image bytes */
        if (fread(buffer, 1, 8, encInfo->fptr_src_image) != 8)
            return e_failure;

        /* Encode one character */
        encode_byte_to_lsb(magic_string[i], buffer);

        /* Write modified image bytes */
        if (fwrite(buffer, 1, 8, encInfo->fptr_stego_image) != 8)
            return e_failure;
    }

    return e_success;
}

/*
 * Function : encode_secret_file_extn_size
 * Input    : size - length of the extension string, encInfo - file pointers
 * Output   : e_success if the 32-bit size was hidden in the next 32 image bytes
 */
Status encode_secret_file_extn_size(int size, EncodeInfo *encInfo)
{
    char buffer[32]; /* 32 image bytes = room for one 32-bit number */

    /* Read 32 image bytes */
    if (fread(buffer, 1, sizeof(buffer),
              encInfo->fptr_src_image) != sizeof(buffer))
    {
        return e_failure;
    }

    /* Encode extension size */
    encode_size_to_lsb(size, buffer);

    /* Write modified image bytes */
    return fwrite(buffer, 1, sizeof(buffer),
                  encInfo->fptr_stego_image) == sizeof(buffer)
               ? e_success
               : e_failure;
}

/*
 * Function : encode_secret_file_extn
 * Input    : file_extn - extension string (e.g. ".txt"), encInfo - file pointers
 * Output   : e_success if every character of the extension was hidden
 */
Status encode_secret_file_extn(const char *file_extn, EncodeInfo *encInfo)
{
    char buffer[8]; /* 8 image bytes per extension character */
    size_t i;

    for (i = 0; i < strlen(file_extn); i++)
    {
        /* Read 8 image bytes */
        if (fread(buffer, 1, sizeof(buffer),
                  encInfo->fptr_src_image) != sizeof(buffer))
        {
            return e_failure;
        }

        /* Encode extension character */
        encode_byte_to_lsb(file_extn[i], buffer);

        /* Write modified image bytes */
        if (fwrite(buffer, 1, sizeof(buffer),
                   encInfo->fptr_stego_image) != sizeof(buffer))
        {
            return e_failure;
        }
    }

    return e_success;
}

/*
 * Function : encode_secret_file_size
 * Input    : file_size - size of the secret file in bytes, encInfo - file pointers
 * Output   : e_success if the 32-bit size was hidden in the next 32 image bytes
 */
Status encode_secret_file_size(long file_size, EncodeInfo *encInfo)
{
    char buffer[32]; /* 32 image bytes = room for one 32-bit number */

    /* Size must be non-negative and fit in 32 bits */
    if (file_size < 0 || (unsigned long)file_size > UINT_MAX)
        return e_failure;

    /* Read 32 image bytes */
    if (fread(buffer, 1, sizeof(buffer),
              encInfo->fptr_src_image) != sizeof(buffer))
    {
        return e_failure;
    }

    /* Encode secret file size */
    encode_size_to_lsb((int)file_size, buffer);

    /* Write modified image bytes */
    return fwrite(buffer, 1, sizeof(buffer),
                  encInfo->fptr_stego_image) == sizeof(buffer)
               ? e_success
               : e_failure;
}

/*
 * Function : encode_secret_file_data
 * Input    : encInfo - file pointers and secret file size
 * Output   : e_success if every byte of the secret file was hidden in the image
 *            (8 image bytes are used for each secret byte)
 */
Status encode_secret_file_data(EncodeInfo *encInfo)
{
    long remaining = encInfo->size_secret_file; /* Secret bytes still to encode */
    char buffer[8];                             /* 8 image bytes per secret byte */

    /* Move pointer to beginning of secret file */
    rewind(encInfo->fptr_secret);

    while (remaining > 0)
    {
        /* Read one byte from the secret file */
        int byte_value = fgetc(encInfo->fptr_secret);

        if (byte_value == EOF)
            return e_failure;

        /* Read 8 bytes from source image */
        if (fread(buffer, 1, sizeof(buffer),
                  encInfo->fptr_src_image) != sizeof(buffer))
        {
            return e_failure;
        }

        /* Encode one secret byte */
        encode_byte_to_lsb((char)byte_value, buffer);

        /* Write modified image bytes */
        if (fwrite(buffer, 1, sizeof(buffer),
                   encInfo->fptr_stego_image) != sizeof(buffer))
        {
            return e_failure;
        }

        remaining--;
    }

    return e_success;
}

/*
 * Function : copy_remaining_img_data
 * Input    : fptr_src - source image, fptr_dest - stego image
 * Output   : e_success if all the remaining (unmodified) bytes were copied
 */
Status copy_remaining_img_data(FILE *fptr_src, FILE *fptr_dest)
{
    char ch;

    /* Copy byte by byte until the end of the source file */
    while (fread(&ch, 1, 1, fptr_src) == 1)
    {
        if (fwrite(&ch, 1, 1, fptr_dest) != 1)
            return e_failure;
    }

    /* Distinguish a read error from normal end-of-file */
    return ferror(fptr_src) ? e_failure : e_success;
}

/*
 * Function : do_encoding
 * Input    : encInfo - validated encoding information
 * Output   : e_success if the secret file was hidden in the stego image
 * Flow     : open files -> check capacity -> copy header -> magic string ->
 *            extension size -> extension -> file size -> file data -> copy rest
 */
Status do_encoding(EncodeInfo *encInfo)
{
    Status result = e_failure; /* Assume failure until every step succeeds */

    /* step 1 -> open input and output files */
    if (open_files(encInfo) != e_success)
    {
        fprintf(stderr, "ERROR: Failed to open input/output files.\n");
        return e_failure;
    }

    printf("INFO: Files opened successfully.\n");

    /* step 2 -> check image capacity */
    if (check_capacity(encInfo) != e_success)
    {
        fprintf(stderr, "ERROR: Capacity validation failed.\n");
        goto cleanup;
    }

    printf("INFO: Image has enough capacity.\n");

    /* step 3 -> copy BMP header */
    if (copy_bmp_header(encInfo->fptr_src_image,
                        encInfo->fptr_stego_image) != e_success)
    {
        goto cleanup;
    }

    /* step 4 -> encode magic string */
    if (encode_magic_string(MAGIC_STRING, encInfo) != e_success)
        goto cleanup;

    /* step 5 -> encode extension size */
    if (encode_secret_file_extn_size(
            (int)strlen(encInfo->extn_secret_file), encInfo) != e_success)
    {
        goto cleanup;
    }

    /* step 6 -> encode extension */
    if (encode_secret_file_extn(
            encInfo->extn_secret_file, encInfo) != e_success)
    {
        goto cleanup;
    }

    /* step 7 -> encode secret file size */
    if (encode_secret_file_size(
            encInfo->size_secret_file, encInfo) != e_success)
    {
        goto cleanup;
    }

    /* step 8 -> encode secret file data */
    if (encode_secret_file_data(encInfo) != e_success)
        goto cleanup;

    /* step 9 -> copy remaining image bytes */
    if (copy_remaining_img_data(
            encInfo->fptr_src_image,
            encInfo->fptr_stego_image) != e_success)
    {
        goto cleanup;
    }

    result = e_success;

/* Single exit point: always close every opened file, on success or failure */
cleanup:
    if (encInfo->fptr_src_image)
        fclose(encInfo->fptr_src_image);

    if (encInfo->fptr_secret)
        fclose(encInfo->fptr_secret);

    if (encInfo->fptr_stego_image)
        fclose(encInfo->fptr_stego_image);

    /* Set to NULL to avoid dangling pointers */
    encInfo->fptr_src_image = NULL;
    encInfo->fptr_secret = NULL;
    encInfo->fptr_stego_image = NULL;

    return result;
}