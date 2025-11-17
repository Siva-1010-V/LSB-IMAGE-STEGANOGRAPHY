#include <stdio.h>
#include<string.h>
#include "common.h"
#include "encode.h"
#include "types.h"

/* Get image size
 * Input: Image file ptr
 * Output: width * height * bytes per pixel (3 in our case)
 * Description: In BMP Image, width is stored in offset 18,
 * and height after that. size is 4 bytes
 */

uint get_image_size_for_bmp(FILE *fptr_image)
{
    uint Width, Height;
    // Seek to 18th byte
    fseek(fptr_image, 18, SEEK_SET);

    // Read the width (an int)
    fread(&Width, sizeof(int), 1, fptr_image);
    printf("INFO : Width = %u\n", Width);

    // Read the height (an int)
    fread(&Height, sizeof(int), 1, fptr_image);
    printf("INFO : Height = %u\n", Height);

    // Return image capacity
    return Width * Height * 3;
}

/* Get file size */
uint get_file_size(FILE *fptr_secret)
{
    fseek(fptr_secret, 0, SEEK_END);
    uint size = ftell(fptr_secret);
    rewind(fptr_secret);
    return size;
}

/* Encode a byte into LSB of image data array */
Status encode_byte_to_lsb(char data, char *image_buffer)
{
    for(int i = 0 ; i < 8 ; i++)
    {
        int bit = (data >> (7-i)) & 1 ;
        image_buffer[i] = (image_buffer[i] & (~1)) | bit ; 
    }
    return e_success;
}

/* Encode function, which does the real encoding */
Status encode_int_to_lsb(int data, char *image_buffer)
{
    for(int i = 0 ; i < 32 ; i++)
    {
        int bit = (data >> (31-i)) & 1;
        image_buffer[i] = ( image_buffer[i] & (~1) ) | bit;
    }
    return e_success;
}

Status read_and_validate_encode_args(char *argv[], EncodeInfo *encInfo)
{
    if ( argv[2][0] != '.' )
    {
        char *ext = strstr(argv[2], ".bmp");
        if (ext != NULL && strcmp(ext, ".bmp") == 0)
        {
            encInfo -> src_image_fname = argv[2];    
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

    if ( argv[3][0] != '.' )
    {
        char *ext = strstr(argv[3], ".");
        if (ext != NULL &&
           (strcmp(ext, ".txt") == 0 || strcmp(ext, ".c") == 0 ||
            strcmp(ext, ".h") == 0 || strcmp(ext, ".sh") == 0))
        {
            encInfo->secret_fname = argv[3];
            printf("INFO: Output File mentioned. Creating %s File\n", argv[3]);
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
    
    if ( argv[4] )
    {
        if ( argv[4][0] != '.' )
        {
            char *ext = strstr(argv[4], ".bmp");
            if (ext != NULL && strcmp(ext, ".bmp") == 0)
            {
                encInfo->stego_image_fname = argv[4];
                printf("INFO: Output File mentioned. Creating %s File\n", argv[4]);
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
    }
    else
    {
        /* When output not specified in argv */
        printf("INFO: Output File not mentioned. Creating default.bmp as default\n");
        encInfo -> stego_image_fname = "default.bmp";
    }

    return e_success;
}

/* Get File pointers for i/p and o/p files */
Status open_files(EncodeInfo *encInfo)
{
    // Src Image file
    encInfo->fptr_src_image = fopen(encInfo->src_image_fname, "rb");
    // Do Error handling
    if (encInfo->fptr_src_image == NULL)
    {
    	perror("fopen");
    	fprintf(stderr, "ERROR: Unable to open file %s\n", encInfo->src_image_fname);

    	return e_failure;
    }

    // Secret file
    encInfo->fptr_secret = fopen(encInfo->secret_fname, "rb");
    // Do Error handling
    if (encInfo->fptr_secret == NULL)
    {
    	perror("fopen");
    	fprintf(stderr, "ERROR: Unable to open file %s\n", encInfo->secret_fname);

    	return e_failure;
    }

    // Stego Image file
    encInfo->fptr_stego_image = fopen(encInfo->stego_image_fname, "wb");
    // Do Error handling
    if (encInfo->fptr_stego_image == NULL)
    {
    	perror("fopen");
    	fprintf(stderr, "ERROR: Unable to open file %s\n", encInfo->stego_image_fname);

    	return e_failure;
    }

    // No failure return e_success
    return e_success;
}

/* Copy bmp image header */
Status copy_bmp_header(FILE *fptr_src_image, FILE *fptr_dest_image)
{
    char Header_arr[54];
    
    rewind(fptr_src_image);
    fread(Header_arr , 1 , 54 , fptr_src_image);//copy 54 bytes of header
    fwrite(Header_arr , 1 , 54 , fptr_dest_image);// stroe 54 bytes in fptr_dest_image

    if(ftell(fptr_src_image) == ftell(fptr_dest_image))
    {
        printf("INFO : Header File Copied .\n");
        return e_success;
    }
    return e_failure;
}

Status check_capacity(EncodeInfo *encInfo)
{
    int header = 54;                            
    int magic_string = strlen(MAGIC_STRING);
    int extn_size = sizeof(int);

    char* ptr = strstr(encInfo -> secret_fname,"." );
    strcpy(encInfo -> extn_secret_file, ptr);
    int extn = strlen(encInfo -> extn_secret_file);

    int secret_size = sizeof(int);

    encInfo -> size_secret_file = get_file_size(encInfo->fptr_secret);

   // printf("Header = %d\nmagic_string = %d\nextn_size = %d\nextn = %d\nsecret_size = %d\nfile_size = %ld\n", header , magic_string , extn_size , extn , secret_size , encInfo -> size_secret_file );

    int encode_data_size = header + ( ( magic_string + extn_size + extn + secret_size + encInfo -> size_secret_file ) * 8 );

    encInfo -> image_capacity = get_image_size_for_bmp( encInfo -> fptr_src_image );

    if ( encInfo -> image_capacity > encode_data_size )
    {
        printf("INFO : Check Capacity Successful.\n");
        return e_success;
    }
    return e_failure;
     

}

/* Store Magic String */
Status encode_magic_string(const char *magic_string, EncodeInfo *encInfo)
{
    char magic_str[8];
    int size = strlen(MAGIC_STRING);
    for(int i=0 ; i < size ; i++)
    {
        fread(magic_str , 1 , 8 , encInfo -> fptr_src_image);

        encode_byte_to_lsb(MAGIC_STRING[i], magic_str);//Encode the magic string 

        fwrite(magic_str , 1 , 8 , encInfo -> fptr_stego_image);
    }
    if(ftell(encInfo -> fptr_src_image) == ftell(encInfo -> fptr_stego_image))
    {
        printf("INFO : Magic String %s is Successfully Encoded.\n",MAGIC_STRING);
        return e_success;
    }
    return e_failure;

}

/* Encode secret file extenstion */
Status encode_secret_file_extn_size(const char *file_extn, EncodeInfo *encInfo)
{
    char image_buffer[32];

    fread(image_buffer , 1 , 32 , encInfo -> fptr_src_image);//getting 32 byte from lsb to fptr_src_image

    encode_int_to_lsb(strlen(file_extn) , image_buffer);

    fwrite(image_buffer , 1 , 32 , encInfo -> fptr_stego_image);//Encode it in 32 byte of fptr_stego_image

    if(ftell(encInfo -> fptr_src_image) == ftell(encInfo -> fptr_stego_image))
    {
        printf("INFO : FILE_EXTN_SIZE %s\n",image_buffer);
        return e_success;
    }
    return e_failure;
}

/*Extention size of  file ( eg. .bmp, .c , etc)*/
Status encode_secret_file_extn(const char *file_extn, EncodeInfo *encInfo)
{
    char image_buffer[8];
    int size = strlen(file_extn);
    for(int i = 0 ; i < size ; i++)
    {
        fread(image_buffer, 1 , 8 , encInfo -> fptr_src_image);

        encode_byte_to_lsb(file_extn[i], image_buffer);

        fwrite(image_buffer , 1 , 8 , encInfo -> fptr_stego_image);
    }

    if(ftell(encInfo -> fptr_src_image) == ftell(encInfo -> fptr_stego_image))
    {
        return e_success;
    }
    return e_failure;

}

/* Encode secret file size */
Status encode_secret_file_size(long file_size, EncodeInfo *encInfo)
{
    char image_buffer[32];

    fread(image_buffer , 1 , 32 , encInfo -> fptr_src_image ); //getting the file size

    encode_int_to_lsb( file_size , image_buffer);

    fwrite(image_buffer , 1 , 32 , encInfo -> fptr_stego_image);//encode it in fptr_stego_image

    if (ftell(encInfo -> fptr_src_image) == ftell(encInfo -> fptr_stego_image) )
    {
        return e_success;
    }
    else
    {
        return e_failure;
    }
}

/* Encode secret file data*/
Status encode_secret_file_data(EncodeInfo *encInfo)
{
    char secret_arr[8];
    rewind(encInfo -> fptr_secret);

    for(long i = 0 ; i < encInfo -> size_secret_file ; i++)
    {
        fread(encInfo -> secret_data , 1 , 1, encInfo -> fptr_secret);//getting one byte from secret and encode in source file 
        fread(secret_arr,1,8,encInfo -> fptr_src_image);//getting 8 byte from src_image

        encode_byte_to_lsb(encInfo -> secret_data[0], secret_arr);//call byte to lsb
        fwrite(secret_arr , 1 , 8 , encInfo -> fptr_stego_image);//encode in stego_image
    }

    if (ftell (encInfo -> fptr_src_image) == ftell(encInfo -> fptr_stego_image) )//check the file in same place or not
    {
        return e_success;
    }
    else
    {
        return e_failure;
    }
}

/* Copy remaining image bytes from src to stego image after encoding */
Status copy_remaining_img_data(FILE *fptr_src, FILE *fptr_dest)
{
    int ch;
    while((ch=getc(fptr_src))!=EOF)//copy files until the EOF
    {
        fputc(ch,fptr_dest);
    }
    if(ftell(fptr_src) ==  ftell(fptr_dest))
    {
        printf("INFO : Remaining files copied successfully\n");
        return e_success;
    }
    else
    {
        return e_failure;
    }
}


/* Perform the encoding */
Status do_encoding(EncodeInfo *encInfo)
{
    if(open_files(encInfo) == e_success)
    {
       
        if(check_capacity(encInfo) == e_success)
        {
            
            if(copy_bmp_header(encInfo->fptr_src_image ,encInfo->fptr_stego_image) == e_success)
            {
                
                if(encode_magic_string(MAGIC_STRING, encInfo) == e_success)
                {
                    
                    if(encode_secret_file_extn_size( encInfo -> extn_secret_file , encInfo) ==e_success)
                    {
                        
                        if(encode_secret_file_extn( strstr( encInfo -> secret_fname , "." ), encInfo) == e_success)
                        {
                           
                            if(encode_secret_file_size( get_file_size(encInfo->fptr_secret), encInfo)==e_success)
                            {
                              
                                if( encode_secret_file_data(encInfo)==e_success)
                                {
                                   
                                    if(copy_remaining_img_data(encInfo -> fptr_src_image, encInfo -> fptr_stego_image) ==e_success)
                                    {
                            
                                        fclose(encInfo -> fptr_src_image);
                                        fclose(encInfo -> fptr_stego_image);
                                        fclose(encInfo -> fptr_secret);
                                        printf("INFO : Encoding Successful \n");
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