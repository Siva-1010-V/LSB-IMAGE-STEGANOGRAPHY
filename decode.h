
#ifndef DECODE_H
#define DECODE_H

#include "types.h" 

#define MAX_SECRET_BUF_SIZE 1
#define MAX_IMAGE_BUF_SIZE (MAX_SECRET_BUF_SIZE * 8)
#define MAX_FILE_SUFFIX 4

typedef struct DecodeInfo
{
    /* Output Image info */
    char *Output_image_fname;
    FILE *fptr_output_image;
    
    /* Output File Info */
    char *Output_fname;
    FILE *fptr_output;
    char extn_secret_file[MAX_FILE_SUFFIX];
    char secret_data[MAX_SECRET_BUF_SIZE];
    long ext_size_secret_file;
    long size_secret_file;
    char magic_string[100];

} DecodeInfo;


/* Encoding function prototype */

/* Read and validate Encode args from argv */
Status read_and_validate_decode(char *argv[], DecodeInfo*dencInfo);

/* Perform the decoding */
Status do_Decoding(DecodeInfo *dencInfo);

/* Get File pointers for i/p */
Status open_files_decode(DecodeInfo *dencInfo);

/* Skip bmp image header */
Status skip_bmp_header(FILE *fptr_output_image);

/* Decode and check Magic String */
Status decode_magic_string(DecodeInfo *dencInfo);

/* decode secret file extenstion */
Status Decode_secret_file_extn_size(int extn_size, DecodeInfo *dencInfo);

/* decode secret file extenstion */
Status decode_secret_file_extn(DecodeInfo *dencInfo);

//open file after extention 
Status open_output_files_decode(DecodeInfo *decInfo);

/* decode secret file size */
Status decode_secret_file_size(DecodeInfo *dencInfo);

/* decode secret file data*/
Status decode_secret_file_data(DecodeInfo *dencInfo);

/* Decode function, which does the real decoding */
char decode_byte_to_lsb(char data,char *image_buffer);

/* decode a byte into LSB of image data array */
int decode_int_to_lsb(int data, char *image_buffer);

#endif
