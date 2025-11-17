#include <stdio.h>
#include<string.h>
#include "common.h"
#include "decode.h"
#include "types.h"

//Read and validate the input for decoding
Status read_and_validate_decode(char *argv[], DecodeInfo *dencInfo)
{
    if(argv[2][0] != '.')
    {

       char *temp = strstr(argv[2], ".bmp");
        if (temp != NULL && strcmp(temp, ".bmp") == 0)
        {
            dencInfo -> Output_image_fname = argv[2]; //store in Output_image_fname
        }
        else
        {
            return e_failure;
        }
    }
    else
    {
        return e_failure;
    }

    if(argv[3] == NULL)
    {
        dencInfo -> Output_fname = "output";//default name if not given
    }
    else
    {
        if(argv[3][0] != '.')
        {
            dencInfo -> Output_fname = argv[3];
        }
        else
        {
            return e_failure;
        }
    }
    return e_success;
}

//open the files for decoding
Status open_files_decode(DecodeInfo *dencInfo)
{
    //open the file in read mode.
    dencInfo -> fptr_output_image = fopen(dencInfo -> Output_image_fname , "rb");

    if(dencInfo -> fptr_output_image == NULL)
    {
        perror("fopen");
    	fprintf(stderr, "ERROR: Unable to open file %s\n", dencInfo -> Output_image_fname);

    	return e_failure;
    }
    printf("INFO : Open Files successful. \n");
    return e_success;
}

/* decode a byte fron LSB to image data array*/
char decode_byte_to_lsb(char data,char *image_buffer)
{
    data = 0;
    for (int i = 0; i < 8; i++)
    {
        int bit =  (image_buffer[i] & 1);
        bit = bit << (7 - i);
        data = data | bit;
    }
    return data;
}

/* Decode byte to LSB to get the size of the File */
int decode_int_to_lsb(int data, char *image_buffer)
{
    data = 0;
    for (int i = 0; i < 32; i++)
    {
        int bit =  (image_buffer[i] & 1);
        bit = bit << (31 - i);
        data = data | bit ;
    }
    return data;
}

/* skip the 54 bytes of bmp File */
Status skip_bmp_header(FILE *fptr_output_image)
{
    rewind(fptr_output_image);
    fseek(fptr_output_image ,  54 , SEEK_SET);
    if(ftell(fptr_output_image) != 54)
    {
        printf("INFO : Header is not shifted ... %lu\n",ftell(fptr_output_image));
        return e_failure;
    }
    printf("INFO : Skip_header_successful\n");
    return e_success;
}

//Decode the magic string
Status decode_magic_string(DecodeInfo *dencInfo)
{
    char decode_str[8];  // buffer for decoded magic string
    int size = strlen(MAGIC_STRING);

    for (int i = 0; i < size; i++)
    {
        // decode one character from 8 bytes of stego image
        fread(decode_str,1,8,dencInfo -> fptr_output_image);
       dencInfo->magic_string[i] = decode_byte_to_lsb(0,decode_str);
    }

      dencInfo->magic_string[size] = '\0';  // null terminate

    // verify decoded string
    if (strcmp( dencInfo->magic_string, MAGIC_STRING) == 0)
    {
        printf("INFO : Magic string verified: %s\n",dencInfo->magic_string);
        return e_success;
    }
    else
    {
        printf("Magic string mismatched ! Expected: %s, Got: %s\n", MAGIC_STRING,dencInfo->magic_string);
        return e_failure;
    }
}

/* Extern File size */
Status Decode_secret_file_extn_size(int extn_size, DecodeInfo *dencInfo)
{
    //printf("Position of the file pointer in extn_size %lu\n",ftell(dencInfo -> fptr_output_image));
    char image_buffer[32];
    if( (fread(image_buffer , 1 , 32 , dencInfo -> fptr_output_image)) !=32 )
    {
        printf("Unable to raed data error !\n");
        return e_failure;
    }

    dencInfo ->ext_size_secret_file = decode_int_to_lsb(0 , image_buffer);
    printf("INFO : size of secret file size %ld\n",dencInfo->ext_size_secret_file);
    return e_success;
}

//decode secret file extention
Status decode_secret_file_extn(DecodeInfo *dencInfo)
{
    char image_buffer[8];
    int size = dencInfo -> ext_size_secret_file;

    for(int i = 0 ; i < size ; i++)
    {
        if(fread(image_buffer , 1 , 8 , dencInfo -> fptr_output_image) != 8 )
        {
            printf("ERROR ! Byte not copied\n");
            return e_failure;
        }
        dencInfo -> extn_secret_file[i]  = decode_byte_to_lsb(0 , image_buffer);
    }
     dencInfo -> extn_secret_file[size]='\0';
    printf("INFO : Decoded file extension: %s\n", dencInfo->extn_secret_file);
    return e_success;
}

//open files for output.txt
Status open_output_files_decode(DecodeInfo *decInfo)
{
    char temp[100], final[100];
    strcpy(temp,decInfo->Output_fname);

    char *base = strtok(temp, ".");
    char *user_ext = strtok(NULL, ".");

    if (user_ext != NULL && strcmp(user_ext,decInfo->extn_secret_file) == 0)
    {
        strcpy(final, decInfo->Output_fname);
    }
    else
    {
        strcpy(final, base);
        strcat(final, decInfo->extn_secret_file);
    }

    decInfo->fptr_output = fopen(final, "wb");
    if (decInfo->fptr_output == NULL)
    {
        printf("Error: Unable to create output file\n");
        return e_failure;
    }

    printf("INFO : Output file created as %s\n", final);
    return e_success;
}

//decode secret file size
Status decode_secret_file_size(DecodeInfo *dencInfo)
{
    char arr[32];

    if(fread(arr , 1 , 32 , dencInfo -> fptr_output_image) != 32)
    {
        printf("ERROR ! NOT COPIED \n");
        return e_failure;
    }
   dencInfo -> size_secret_file = decode_int_to_lsb( 0, arr);
    printf("INFO : Secret File size : %ld\n", dencInfo -> size_secret_file);
    return e_success;
}

//Decode secret file data
Status decode_secret_file_data(DecodeInfo *dencInfo)
{
    char image_buffer[8];
    char ch;
    long file_size =  dencInfo -> size_secret_file;
    printf("INFO : Secret Data -> ");
    for(long i = 0 ; i < file_size ; i++)
    {
        if(fread(image_buffer , 1 , 8 , dencInfo -> fptr_output_image) != 8)
        {
            printf("ERROR ! byte not copied \n");
            return e_failure;
        }
        ch = decode_byte_to_lsb(0 , image_buffer);
        printf("%c",ch);

        if(fwrite(&ch , 1 , 1 , dencInfo -> fptr_output) != 1)
        {
            printf("ERROR ! Data not copied \n");
            return e_failure;
        }
    }
    printf("INFO : File points to end of secret data decoding...%ld\n", ftell(dencInfo->fptr_output_image));
    return e_success;
}



/* Perform the decoding */
Status do_Decoding(DecodeInfo *dencInfo)
{
    if(open_files_decode(dencInfo) == e_success)
    {
        if(skip_bmp_header(dencInfo -> fptr_output_image) == e_success)
        {
            if(decode_magic_string(dencInfo) == e_success)
            {
                if(Decode_secret_file_extn_size(0, dencInfo) == e_success)
                {
                    if(decode_secret_file_extn(dencInfo) == e_success)
                    {
                        if(open_output_files_decode(dencInfo) == e_success)
                        {
                            if(decode_secret_file_size(dencInfo) == e_success)
                            {
                                if(decode_secret_file_data(dencInfo) == e_success)
                                {
                                    fclose(dencInfo -> fptr_output_image);
                                    fclose(dencInfo -> fptr_output);
                                    printf("INFO : Decoding Successfully Done \n");
                                    return e_success;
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
    
