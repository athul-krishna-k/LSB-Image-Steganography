#include <stdio.h>
#include "encode.h"
#include "types.h"
#include <string.h>
#include "common.h"

/* Function Definitions */

/* Get image size
 * Input: Image file ptr
 * Output: width * height * bytes per pixel (3 in our case)
 * Description: In BMP Image, width is stored in offset 18,
 * and height after that. size is 4 bytes
 */
uint get_image_size_for_bmp(FILE *fptr_image)
{
    uint width, height;

    fseek(fptr_image, 18, SEEK_SET);

    fread(&width, sizeof(int), 1, fptr_image);
    printf("width = %u\n", width);

    fread(&height, sizeof(int), 1, fptr_image);
    printf("height = %u\n", height);

    return width * height * 3;
}

/* Get file size */
uint get_file_size(FILE *fptr)
{
    fseek(fptr, 0, SEEK_END);
    uint len = ftell(fptr);
    rewind(fptr);
    return len;
}

/* Read and validate Encode args */
Status read_and_validate_encode_args(char *argv[], EncodeInfo *encInfo)
{
    char *ptr = strstr(argv[2], ".bmp");
    if ((ptr != NULL) && (strcmp(ptr, ".bmp") == 0))
        encInfo->src_image_fname = argv[2];
    else
    {
        printf("Only (.bmp) files can be used\n");
        return e_failure;
    }

    char *str = strstr(argv[3], ".");
    if (str != NULL && (strcmp(str, ".txt") == 0 || strcmp(str, ".c") == 0 || strcmp(str, ".h") == 0 || strcmp(str, ".sh") == 0))
        encInfo->secret_fname = argv[3];
    else
        return e_failure;

    if (argv[4] != NULL)
    {
        char *qtr = strstr(argv[4], ".bmp");
        if (qtr != NULL && strcmp(qtr, ".bmp") == 0)
        {
            encInfo->stego_image_fname = argv[4];
            return e_success;
        }
        else
        {
            printf("Enter the correct format(.bmp)\n");
            return e_failure;
        }
    }
    else
    {
        printf("INFO: Output File not mentioned. Creating stego_img.bmp as default\n");
        encInfo->stego_image_fname = "stego_img.bmp";
        return e_success;
    }
}

/* Open files */
Status open_files(EncodeInfo *encInfo)
{
    printf("INFO: Opening required files\n");

    encInfo->fptr_src_image = fopen(encInfo->src_image_fname, "r");   // changed
    if (encInfo->fptr_src_image == NULL)
    {
        perror("fopen");
        return e_failure;
    }
    printf("INFO: Opened %s\n", encInfo->src_image_fname);

    encInfo->fptr_secret = fopen(encInfo->secret_fname, "r");   // changed
    if (encInfo->fptr_secret == NULL)
    {
        perror("fopen");
        return e_failure;
    }
    printf("INFO: Opened %s\n", encInfo->secret_fname);

    encInfo->fptr_stego_image = fopen(encInfo->stego_image_fname, "w");   // changed
    if (encInfo->fptr_stego_image == NULL)
    {
        perror("fopen");
        return e_failure;
    }
    printf("INFO: Opened %s\n", encInfo->stego_image_fname);

    return e_success;
}

/* Check capacity */
Status check_capacity(EncodeInfo *encInfo)
{
    encInfo->image_capacity = get_image_size_for_bmp(encInfo->fptr_src_image);
    encInfo->size_secret_file = get_file_size(encInfo->fptr_secret);

    char *ext = strstr(encInfo->secret_fname, ".");
    if (ext == NULL)
        return e_failure;

    int capacity = strlen(MAGIC_STRING) * 8 +
                   32 +
                   strlen(ext) * 8 +
                   32 +
                   (encInfo->size_secret_file * 8);

    if (encInfo->image_capacity > capacity)
        return e_success;
    else
        return e_failure;
}

/* Copy BMP header */
Status copy_bmp_header(FILE *fptr_src_image, FILE *fptr_dest_image)
{
    char imagebuffer[54];

    rewind(fptr_src_image);

    fread(imagebuffer, 54, 1, fptr_src_image);
    fwrite(imagebuffer, 54, 1, fptr_dest_image);

    return e_success;
}

/* Encode magic string */
Status encode_magic_string(const char *magic_string, EncodeInfo *encInfo)
{
    char imagebuffer[8];
    int len = strlen(magic_string);

    for (int i = 0; i < len; i++)
    {
        fread(imagebuffer, 8, 1, encInfo->fptr_src_image);
        encode_byte_to_lsb(magic_string[i], imagebuffer);
        fwrite(imagebuffer, 8, 1, encInfo->fptr_stego_image);
    }
    return e_success;
}

/* Encode extension size */
Status encode_secret_file_extn_size(int size, EncodeInfo *encInfo)
{
    char imagebuffer[32];

    fread(imagebuffer, 32, 1, encInfo->fptr_src_image);
    encode_size_to_lsb(size, imagebuffer);
    fwrite(imagebuffer, 32, 1, encInfo->fptr_stego_image);

    return e_success;
}

/* Encode extension */
Status encode_secret_file_extn(const char *file_extn, EncodeInfo *encInfo)
{
    char imagebuffer[8];
    int len = strlen(file_extn);

    for (int i = 0; i < len; i++)
    {
        fread(imagebuffer, 8, 1, encInfo->fptr_src_image);
        encode_byte_to_lsb(file_extn[i], imagebuffer);
        fwrite(imagebuffer, 8, 1, encInfo->fptr_stego_image);
    }
    return e_success;
}

/* Encode file size */
Status encode_secret_file_size(long file_size, EncodeInfo *encInfo)
{
    char imagebuffer[32];

    fread(imagebuffer, 32, 1, encInfo->fptr_src_image);
    encode_size_to_lsb(file_size, imagebuffer);
    fwrite(imagebuffer, 32, 1, encInfo->fptr_stego_image);

    return e_success;
}

/* Encode data */
Status encode_secret_file_data(EncodeInfo *encInfo)
{
    char imagebuffer[8];
    char ch;

    rewind(encInfo->fptr_secret);

    while (fread(&ch, 1, 1, encInfo->fptr_secret) == 1)
    {
        fread(imagebuffer, 8, 1, encInfo->fptr_src_image);
        encode_byte_to_lsb(ch, imagebuffer);
        fwrite(imagebuffer, 8, 1, encInfo->fptr_stego_image);
    }

    return e_success;
}

/* Copy remaining data */
Status copy_remaining_img_data(FILE *fptr_src, FILE *fptr_dest)
{
    char ch;

    while (fread(&ch, 1, 1, fptr_src) > 0)
    {
        fwrite(&ch, 1, 1, fptr_dest);
    }
    return e_success;
}

/* Encode byte */
Status encode_byte_to_lsb(char data, char *image_buffer)
{
    for (int i = 0; i < 8; i++)
    {
        char bit = (data >> (7 - i)) & 1;
        image_buffer[i] &= ~1;
        image_buffer[i] |= bit;
    }
    return e_success;
}

/* Encode size */
Status encode_size_to_lsb(long size, char *imageBuffer)
{
    for (int i = 0; i < 32; i++)
    {
        char bit = (size >> (31 - i)) & 1;
        imageBuffer[i] &= ~1;
        imageBuffer[i] |= bit;
    }
    return e_success;
}

/* Main encoding */
Status do_encoding(EncodeInfo *encInfo)
{
    if (open_files(encInfo) == e_success)
    {
        if (check_capacity(encInfo) == e_success)
        {
            if (copy_bmp_header(encInfo->fptr_src_image, encInfo->fptr_stego_image) == e_success)
            {
                if (encode_magic_string(MAGIC_STRING, encInfo) == e_success)
                {
                    char *ext = strstr(encInfo->secret_fname, ".");
                    if (ext == NULL)
                        return e_failure;

                    int ext_size = strlen(ext);

                    if (encode_secret_file_extn_size(ext_size, encInfo) == e_success)
                    {
                        if (encode_secret_file_extn(ext, encInfo) == e_success)
                        {
                            if (encode_secret_file_size(encInfo->size_secret_file, encInfo) == e_success)
                            {
                                if (encode_secret_file_data(encInfo) == e_success)
                                {
                                    if (copy_remaining_img_data(encInfo->fptr_src_image, encInfo->fptr_stego_image) == e_success)
                                    {
                                        return e_success;
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }
    return e_failure;
}