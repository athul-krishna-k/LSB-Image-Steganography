#include <stdio.h>
#include <string.h>
#include "decode.h"
#include "types.h"
#include "common.h"

/* Read and validate decode arguments */
Status read_and_validate_decode_args(char *argv[], DecodeInfo *decInfo)
{
    char *ptr = strstr(argv[2], ".bmp"); // checking if input file has (.bmp)

    if ((ptr != NULL) && (strcmp(ptr, ".bmp") == 0))
        decInfo->stego_image_fname = argv[2]; // store file name
    else
    {
        printf("Only (.bmp) files can be used\n");
        return e_failure;
    }

    /* checking if output file name is given */
    if (argv[3] != NULL)
    {
        decInfo->secret_fname = argv[3];
        return e_success;
    }
    else
    {
        decInfo->secret_fname = "secret2"; // default file name
        return e_success;
    }
}

/* Open stego image file */
Status open_files2(DecodeInfo *decInfo)
{
    printf("INFO: Opening required files for decoding\n");

    decInfo->fptr_stego_image = fopen(decInfo->stego_image_fname, "r");

    if (decInfo->fptr_stego_image == NULL)
    {
        perror("fopen");
        fprintf(stderr, "ERROR: Unable to open file %s\n", decInfo->stego_image_fname);
        return e_failure;
    }

    return e_success;
}

/* Decode magic string */
Status decode_magic_string(const char *magic_string, DecodeInfo *decInfo)
{
    printf("INFO: Decoding magic string\n");

    char imagebuffer[8];
    int len = strlen(magic_string);
    char decode_string[len + 1];

    for (int i = 0; i < len; i++)
    {
        fread(imagebuffer, 8, 1, decInfo->fptr_stego_image);
        decode_string[i] = decode_byte_from_lsb(imagebuffer);
    }

    decode_string[len] = '\0';

    if (strcmp(decode_string, magic_string) == 0)
    {
        printf("INFO: Magic string matched\n");
        return e_success;
    }
    else
        return e_failure;
}

/* Decode extension size */
Status decode_secret_file_extn_size(DecodeInfo *decInfo)
{
    printf("INFO: Decoding secret file extension size\n");

    char imagebuffer[32];

    fread(imagebuffer, 32, 1, decInfo->fptr_stego_image);
    decInfo->size_secret_extn = decode_size_from_lsb(imagebuffer);

    printf("INFO: Extension size = %ld\n", decInfo->size_secret_extn);

    return e_success;
}

/* Decode extension */
Status decode_secret_file_extn(DecodeInfo *decInfo)
{
    printf("INFO: Decoding secret file extension\n");

    char imagebuffer[8];

    for (int i = 0; i < decInfo->size_secret_extn; i++)
    {
        fread(imagebuffer, 8, 1, decInfo->fptr_stego_image);
        decInfo->extn_secret_file[i] = decode_byte_from_lsb(imagebuffer);
    }

    decInfo->extn_secret_file[decInfo->size_secret_extn] = '\0';

    return e_success;
}

/* Decode secret file size */
Status decode_secret_file_size(DecodeInfo *decInfo)
{
    printf("INFO: Decoding secret file size\n");

    char imagebuffer[32];

    fread(imagebuffer, 32, 1, decInfo->fptr_stego_image);
    decInfo->size_secret_file = decode_size_from_lsb(imagebuffer);

    return e_success;
}

/* Decode secret file data */
Status decode_secret_file_data(DecodeInfo *decInfo)
{
    printf("INFO: Decoding secret file data\n");

    char ch;
    char imagebuffer[8];

    for (int i = 0; i < decInfo->size_secret_file; i++)
    {
        fread(imagebuffer, 8, 1, decInfo->fptr_stego_image);
        ch = decode_byte_from_lsb(imagebuffer);
        fputc(ch, decInfo->fptr_secret);
    }

    return e_success;
}

/* Decode 32-bit size from LSB */
int decode_size_from_lsb(char *imageBuffer)
{
    int size = 0;

    for (int i = 0; i < 32; i++)
    {
        size = size << 1;
        size = size | (imageBuffer[i] & 1);
    }

    return size;
}

/* Decode one byte from LSB */
char decode_byte_from_lsb(char *image_buffer)
{
    char ch = 0;

    for (int i = 0; i < 8; i++)
    {
        char bit = image_buffer[i] & 1;
        ch = (ch << 1) | bit;
    }

    return ch;
}

/* Main decoding function */
Status do_decoding(DecodeInfo *decInfo)
{
    if (open_files2(decInfo) == e_success)
    {
        printf("INFO: Skipping BMP header (54 bytes)\n");

        fseek(decInfo->fptr_stego_image, 54, SEEK_SET);

        if (decode_magic_string(MAGIC_STRING, decInfo) == e_success)
        {
            if (decode_secret_file_extn_size(decInfo) == e_success)
            {
                if (decode_secret_file_extn(decInfo) == e_success)
                {
                    char output_fname[100];

                    char temp_name[100];
                    strcpy(temp_name, decInfo->secret_fname);

                    char *token = strtok(temp_name, ".");
                    if (token != NULL)
                        strcpy(output_fname, token);

                    strcat(output_fname, decInfo->extn_secret_file);

                    decInfo->fptr_secret = fopen(output_fname, "w");

                    printf("INFO: Creating output file %s\n", output_fname);

                    if (decInfo->fptr_secret == NULL)
                    {
                        perror("fopen");
                        return e_failure;
                    }

                    printf("INFO: Output file opened successfully\n");

                    if (decode_secret_file_size(decInfo) == e_success)
                    {
                        if (decode_secret_file_data(decInfo) == e_success)
                        {
                            return e_success;
                        }
                        return e_failure;
                    }
                    else
                        return e_failure;
                }
                else
                    return e_failure;
            }
            else
                return e_failure;
        }
        else
            return e_failure;
    }
    else
        return e_failure;
}