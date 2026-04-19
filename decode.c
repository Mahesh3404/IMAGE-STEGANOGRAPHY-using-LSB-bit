#include <stdio.h>
#include "decode.h"
#include "types.h"
#include <string.h>
#include"common.h"
d_Status open_decode_files(decodeInfo *decInfo)
{
    decInfo->fptr_stego_image = fopen(decInfo->stego_image_fname, "r");
    if (decInfo->fptr_stego_image == NULL) 
    { 
        return d_failure; 
    }
    printf("Decoding file: %s\n", decInfo->stego_image_fname);
    return d_success;
}
d_Status read_and_validate_decode_args(int argc, char *argv[], decodeInfo *decInfo)
{
    if(argc<3 && argc>4)
    {
        return d_failure;
    }
    else
    {
        if(strstr(argv[2],".bmp")==NULL)
        {
            printf("Invalid Stego Image File Format\n");
            return d_failure;
        }
        else
        {
            decInfo->stego_image_fname=argv[2];
            if(argc==4)
            {
                decInfo->op_secret_fname=argv[3];
            }
            else
            {
                decInfo->op_secret_fname="decoded_secret";
            }
        }
    }
    return e_success;
}
d_Status Skip_copy_bmp_header(FILE *fptr_stego_image)
{
    if(fseek(fptr_stego_image,54,SEEK_SET)!=0)
    {
        return d_failure;
    }
    else
    {
        return d_success;
    }
}
d_Status decode_lsb_to_byte(char *data, char *image_buffer)
{
    *data=0;
    for(int i=0;i<8;i++)
    {
        *data = (*data << 1) | (image_buffer[i] & 1u);
    }
    return d_success;
}
d_Status decode_image_into_data(char *data, int size,FILE *fptr_stego_image)
{
    char d_buffer[8];
    for(int i=0;i<size;i++)
    {
        fread(d_buffer,1,8,fptr_stego_image);
        decode_lsb_to_byte(&data[i],d_buffer);
    }
    return d_success;
}

    // char magic_string[10];
    // printf("Enter the password[MAGIC STRING] to decode the secret data: ");
    // scanf("%5[^\n]",magic_string);
    // if(strlen(D_MAGIC_STRING)!=strlen(magic_string))
    // {
    //     printf("Passwor[MAGIC STRING] Incorrect\n");
    //     return d_failure;
    // }
  
d_Status decode_magic_string(decodeInfo *decInfo)
{
    decode_image_into_data(decInfo->magic_string,
                           strlen(MAGIC_STRING),
                           decInfo->fptr_stego_image);

    decInfo->magic_string[strlen(MAGIC_STRING)] = '\0';

    if (strcmp(MAGIC_STRING, decInfo->magic_string) != 0)
    {
        printf("Magic string mismatch\n");
        return d_failure;
    }  
  return d_success;
}


d_Status decode_lsb_to_size(int *data, char *image_buffer)
{
    *data = 0;

    for (int i = 0; i < 32; i++)
    {
        *data = (*data << 1) | (image_buffer[i] & 1u);
    }

    return d_success;
}

d_Status decode_secret_file_extn_size(decodeInfo *decInfo)
{
    printf("Offset before extn size = %ld\n",ftell(decInfo->fptr_stego_image));
    char buffer[32];

    fread(buffer, 1, 32, decInfo->fptr_stego_image);   // read exactly what encoder wrote
    decode_lsb_to_size(&decInfo->extn_size, buffer);

    printf("Decoded extn_size = %d\n", decInfo->extn_size);
    return d_success;
}

d_Status decode_secret_file_extn(decodeInfo *decInfo)
{
    if(decode_image_into_data(decInfo->op_extn_secret_file,decInfo->extn_size,decInfo->fptr_stego_image)==d_success)
    {
        decInfo->op_extn_secret_file[decInfo->extn_size]='\0';
        return d_success;
    }
}
d_Status decode_secret_file_size(decodeInfo *decInfo)
{
    char buffer[32];
    int size;

    fread(buffer, 1, 32, decInfo->fptr_stego_image);
    decode_lsb_to_size(&size, buffer);

    decInfo->size_secret_file = size;
    printf("Decoded secret file size = %ld\n", decInfo->size_secret_file);

    return d_success;
}
d_Status decode_secret_file_data(decodeInfo *decInfo)
{
    char byte;
    char image_buffer[8];

    for (int i = 0; i < decInfo->size_secret_file; i++)
    {
        fread(image_buffer, 1, 8, decInfo->fptr_stego_image);
        decode_lsb_to_byte(&byte, image_buffer);
        fwrite(&byte, 1, 1, decInfo->fptr_secret);
    }

    return d_success;
}

d_Status do_decoding(decodeInfo *decInfo)
{
    //open files
    if(open_decode_files(decInfo)==d_failure)
    {
        return d_failure;
    }
    else
    {
        printf("All files opened successfully\n");
    }
    //skip bmp header
    if(Skip_copy_bmp_header(decInfo->fptr_stego_image)==d_failure)
    {
        return d_failure;
    }
    else
    {
        printf("Skipped BMP header successfully\n");
    } 
    //decode magic string
    if(decode_magic_string(decInfo)==d_failure)
    {
        
        return d_failure;
    }
    else
    {
        printf("Decoded Magic String successfully\n");
    }
    //decode secret file extension size
    if(decode_secret_file_extn_size(decInfo)==d_failure)
    {
        return d_failure;
    }
    else
    {
        printf("Decoded secret file extension size successfully\n");
    }
    //decode secret file extension
    if(decode_secret_file_extn(decInfo)==d_failure)
    {
        return d_failure;
    }
    else
    {
        printf("Decoded secret file extension successfully\n");
    }
    char outname[100] = "decoded_secret";
    strcat(outname, decInfo->op_extn_secret_file);
    decInfo->op_secret_fname = outname;
    printf("Output secret file name : %s",decInfo->op_secret_fname);
    if((decInfo->fptr_secret=fopen(decInfo->op_secret_fname,"w"))==NULL)
    {
        return d_failure;
    }
    else
    {
        printf("Output secret file opened successfully\n");
    }
    //decode secret file size
    if(decode_secret_file_size(decInfo)==d_failure)
    {
        return d_failure;
    }
    else
    {
        printf("Decoded secret file size successfully\n");
    }
    //decode secret file data
    if(decode_secret_file_data(decInfo)==d_failure)
    {
        return d_failure;
    }
    else
    {
        printf("Decoded secret file data successfully\n");
    }
    return d_success;
}