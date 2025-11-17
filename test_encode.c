#include <stdio.h>
#include "encode.h"
#include "decode.h"
#include "types.h"
#include<string.h>

/* Check operation type */
OperationType check_operation_type(char *argv[])
{
    if(strcmp(argv[1],"-e") == e_success)
    {
        return e_success;
    }
    else if(strcmp(argv[1],"-d") == e_success)
    {
        return e_failure;
    }
    else
    {
        return e_unsupported;
    }
}

int main(int argc,char *argv[])
{
    EncodeInfo encInfo;
    DecodeInfo dencInfo;
    if(argc <= 1)
    {
        printf("Error ! pass parameter encode or decode\n");
        return 0;
    }
    int ret = check_operation_type(argv);

    
    //do-encode
    if(ret == 0)
    {
        if(argc >= 4)
        {
            if((read_and_validate_encode_args(argv, &encInfo)) == e_success)
            {
                printf("INFO : Successfully read and validated\n");
                do_encoding(&encInfo);
            }
            else
            {
                 printf("Error : pass correct Arguments\n");
                 return 0;
            }
        }
        else
        {
            printf("pass correct arguments\n");
            return 0;
        }
    }

    //do-decode
   else if(ret == 1)
    {
        if(argc >= 3)
        {
            if((read_and_validate_decode(argv, &dencInfo)) != e_success)
            {
                printf("INFO : Read and validate failed !");   
                return 0;
            }
            else
            {
                if (do_Decoding(&dencInfo) != e_success)
                {
                    printf("Error : Decoding Failed\n");
                    return 0;
                }

            }
        }
        else
        {
            printf("pass the correct arguments\n");
            return 0;
        }
    }

    else
    {
        printf("Invalid option\n");
    }
    return 0;
}
