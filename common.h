/*
 * File        : common.h
 * Description : Holds constants shared by the encoder and the decoder.
 *               It defines MAGIC_STRING ("#*"), a marker that is hidden at the
 *               start of the encoded data. The decoder checks for it to confirm
 *               that an image really contains hidden data.
 */

#ifndef COMMON_H /* Include guard: prevents this header from being included twice */
#define COMMON_H

/* Magic string to identify whether stegged or not */
/* It is encoded at the start of the hidden data; the decoder checks for it
 * to confirm that the image really contains hidden data. */
#define MAGIC_STRING "#*"

#endif /* End of include guard */