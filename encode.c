#include <stdio.h>
#include <string.h>
#include "encode.h"
#include "types.h"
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
    // Seek to 18th byte
    fseek(fptr_image, 18, SEEK_SET);

    // Read the width (an int)
    fread(&width, sizeof(int), 1, fptr_image);
    printf("width = %u\n", width);

    // Read the height (an int)
    fread(&height, sizeof(int), 1, fptr_image);
    printf("height = %u\n", height);

    // Return image capacity
    return width * height * 3;
}

/* 
 * Get File pointers for i/p and o/p files
 * Inputs: Src Image file, Secret file and
 * Stego Image file
 * Output: FILE pointer for above files
 * Return Value: e_success or e_failure, on file errors
 */
Status open_files(EncodeInfo *encInfo)
{
    // Src Image file
    encInfo->fptr_src_image = fopen(encInfo->src_image_fname, "r");
    // Do Error handling
    if (encInfo->fptr_src_image == NULL)
    {
    	perror("fopen");
    	fprintf(stderr, "ERROR: Unable to open file %s\n", encInfo->src_image_fname);

    	return e_failure;
    }

    // Secret file
    encInfo->fptr_secret = fopen(encInfo->secret_fname, "r");
    // Do Error handling
    if (encInfo->fptr_secret == NULL)
    {
    	perror("fopen");
    	fprintf(stderr, "ERROR: Unable to open file %s\n", encInfo->secret_fname);

    	return e_failure;
    }

    // Stego Image file
    encInfo->fptr_stego_image = fopen(encInfo->stego_image_fname, "w");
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

Status read_and_validate_encode_args(int argc, char *argv[], EncodeInfo *encInfo)
{
    /*Checking the argc is <4 and >5 ; return e_failure
    step 2: check the argv[2] is .bmp or not by strstr; if not return e_failure; if yes store the file name into the stucture (encInfo->src_image_fname) 
    step 3: check the argv[3] it is having '.' is there or not ; if not return e_failure; if yes store the file name into the stucture (encInfo->secret_fname)
    step 4: check the argv[4] is null or not; if it is not null return e_failure; if yes store default file name into the structure "stego.bmp"(encInfo->stego_image_fname)
    
    if all pass then return e_success
    */
    if(argc < 4 || argc > 5)
    {
        return e_failure;
    }
    if(strstr(argv[2],".bmp")==NULL)
    {
        return e_failure;
    }
    encInfo -> src_image_fname = argv[2];
    if(strstr(argv[3],".")==NULL)
    {
        return e_failure;
    }
    encInfo -> secret_fname = argv[3];
    strcpy(encInfo->extn_secret_file,strchr(encInfo->secret_fname,'.'));
    if(argv[4] == NULL)
    {
        encInfo -> stego_image_fname = "stego.bmp";
    }
    else
    {
        if(strstr(argv[4],".bmp")==NULL)
        {
            return e_failure;
        }
        encInfo -> stego_image_fname = argv[4];
    }
    return e_success;
}

uint get_file_size(FILE *fptr)
{
    /*
    -> Use the fseek to move the file pointer to end & 
    -> Use the ftell to find the pos of the file pointer & return the pos.
    */
    fseek(fptr,0,SEEK_SET);
    fseek(fptr,0,SEEK_END);
    return ftell(fptr);
}

Status check_capacity(EncodeInfo *encInfo)
{
    encInfo -> image_capacity = get_image_size_for_bmp(encInfo -> fptr_src_image);
    encInfo -> size_secret_file = get_file_size(encInfo -> fptr_secret);
    rewind(encInfo -> fptr_src_image);
    if(encInfo -> image_capacity > (54+16+32+32+32+(encInfo -> size_secret_file * 8)))
    {
        return e_success;
    }
    else
    {
        return e_failure;
    }
}

Status copy_bmp_header(FILE *fptr_src_image, FILE *fptr_stego_image)
{
    /*
    step-1:Read a 54 bytes from fptr_src_image & store the data into buffer
    step-2:Write a 54 bytes of buffer into the fptr_stego_image

    return e_success;
    */
    char buffer[54];
    uint read_bytes = fread(buffer, 1, 54, fptr_src_image);
    
    if (read_bytes != 54)
    {
        return e_failure;
    }
    // FIX: Use 'fptr_stego_image' instead of 'encInfo->fptr_stego_image'
    fwrite(buffer, 1, 54, fptr_stego_image); 

    printf("%ld\n", ftell(fptr_src_image));
    // FIX: Use 'fptr_stego_image' here too
    printf("%ld\n", ftell(fptr_stego_image)); 

    return e_success;
}

Status encode_byte_to_lsb(char data, char *image_buffer)
{
    /*
    for(8 times)
    {
        step-1:Get the bit from data (MSB-LSB)
        step-2:Clear the lsb bit of arr[i]
        step-3:Set the getting bit into the arr[i]
    } 
        return e_success;
    */
    for(int i=0;i<8;i++)
    {
        char bit=(data>>(7-i)) & 1; //step-1
        image_buffer[i]=(image_buffer[i] & (~1)) | bit; //step-2 and step-3
    }
    return e_success;
}

Status encode_data_to_image(const char *data, int size, FILE *fptr_src_image, FILE *fptr_stego_image)
{
    char buffer[8];
    /*
    for(size times)
    {
        step-1:Read 8 bytes from fptr_src_image & store the date into buffer
        step-2:encode_byte_to_lsb(data[i], buffer);
        step-3:Write 8 bytes of buffer into the fptr_stego_image
    }
        return e_success;
    */
    for(int i=0;i<size;i++)
    {
        fread(buffer,1,8,fptr_src_image);
        encode_byte_to_lsb(data[i],buffer);
        fwrite(buffer,1,8,fptr_stego_image);
    }
    return e_success;
}

Status encode_magic_string(const char *magic_string, EncodeInfo *encInfo)
{
    printf("After header copy src offset : %ld\n",ftell(encInfo -> fptr_src_image));
    encode_data_to_image(magic_string,2, encInfo -> fptr_src_image, encInfo -> fptr_stego_image);
    printf("%ld\n",ftell(encInfo -> fptr_src_image));
    printf("%ld\n",ftell(encInfo -> fptr_stego_image));
    return e_success;
}

Status encode_size_to_lsb(int data, char *image_buffer)
{
    /*
    for(32 times)
    {
        step-1:get the bit from data(MSB-LSB)
        step-2:Clear the lsb bit of arr[i]
        step-3:set the getted bit into the arr[i]
    }
    return e_success;
    */
    for(int i=0;i<32;i++)
    {
        char bit=(data>>(31-i)) & 1; //step-1
        image_buffer[i]=(image_buffer[i] & (~1)) | bit; //step-2 and step-3
    }
}

Status encode_secret_file_extn_size(long extn_file_size, EncodeInfo *encInfo)
{
    char buffer[32];
    /*
    step-1:Read 32 bytes from the src_image and store it into image_buffer
    step-2:encode_size_to_lsb(ext_file_size,buffer);
    step-3:write 32 bytes of buffer into the fptr_stego_image

    return e_success;
    */
    fread(buffer,1,32,encInfo -> fptr_src_image);
    encode_size_to_lsb(extn_file_size,buffer);
    fwrite(buffer,1,32,encInfo -> fptr_stego_image);
    printf("%ld\n",ftell(encInfo -> fptr_src_image));
    printf("%ld\n",ftell(encInfo -> fptr_stego_image));
    return e_success;
}

Status encode_secret_file_extn(const char *file_extn, EncodeInfo *encInfo)
{
    encode_data_to_image(file_extn, strlen(file_extn), encInfo -> fptr_src_image, encInfo -> fptr_stego_image);
    printf("%ld\n",ftell(encInfo -> fptr_src_image));
    printf("%ld\n",ftell(encInfo -> fptr_stego_image));
    return e_success;
}

Status encode_secret_file_size(long file_size, EncodeInfo *encInfo)
{
    char buffer[32];
    /*
    step-1:Read 32 bytes from the fptr_src_image and store the data into buffer
    step-2:encode_size_to_lsb(file_size,buffer);
    step-3:write 32 bytes of buffer into the fptr_stego_image

    return e_success;
    */
    fread(buffer,1,32,encInfo -> fptr_src_image);
    encode_size_to_lsb(file_size,buffer);
    fwrite(buffer,1,32,encInfo -> fptr_stego_image);
    printf("%ld\n",ftell(encInfo -> fptr_src_image));
    printf("%ld\n",ftell(encInfo -> fptr_stego_image));
    return e_success;
}

Status encode_secret_file_data(EncodeInfo *encInfo)
{
    char buffer[encInfo -> size_secret_file];
    /*
    step-1:Read a encInfo -> size_secret_file bytes from encInfo -> fptr_secret & store the data into buffer

     encode_data_to_image(buffer, encInfo -> size_secret_file, encInfo -> fptr_src_image, encInfo -> fptr_stego_image);
    */
    fseek(encInfo -> fptr_secret,0,SEEK_SET);
    fread(buffer,1,encInfo -> size_secret_file,encInfo -> fptr_secret);
    encode_data_to_image(buffer, encInfo -> size_secret_file, encInfo -> fptr_src_image, encInfo -> fptr_stego_image);
    printf("%ld\n",ftell(encInfo -> fptr_src_image));
    printf("%ld\n",ftell(encInfo -> fptr_stego_image));
    return e_success;
}

Status copy_remaining_img_data(FILE *fptr_src, FILE *fptr_dest)
{
    char buffer;
    /*
    loop(EOF)
    {
        step-1:Read 1 byte from fptr_src & store the data into buffer
        step-2:Write 1 byte of buffer into the fptr_dest
    
    */
    while(fread(&buffer,1,1,fptr_src) ==1)
    {
        fwrite(&buffer,1,1,fptr_dest);
    }
    printf("%ld\n",ftell(fptr_src));
    printf("%ld\n",ftell(fptr_dest));
    return e_success;
}

Status do_encoding(EncodeInfo *encInfo)
{
    if (open_files(encInfo) == e_success)
    {
        printf("Open files is a successfully\n");
        if (check_capacity(encInfo) == e_success)
        {
            printf("Check capacity is successfully\n");
            if (copy_bmp_header(encInfo->fptr_src_image, encInfo->fptr_stego_image) == e_success)
            {
                printf("Copied bmp header successfully\n");
                if (encode_magic_string(MAGIC_STRING, encInfo) == e_success)
                {
                    printf("Encoded magic string successfully\n");
                    strcpy(encInfo->extn_secret_file, strstr(encInfo->secret_fname, "."));
                    if (encode_secret_file_extn_size(strlen(encInfo->extn_secret_file), encInfo) == e_success)
                    {
                        printf("Encoded secret file extn size successfully\n");
                        if (encode_secret_file_extn(encInfo->extn_secret_file, encInfo) == e_success)
                        {
                            printf("Encoded secret file extn successfully\n");
                            if (encode_secret_file_size(encInfo->size_secret_file, encInfo) == e_success)
                            {
                                printf("Encoded secret file size successfully\n");
                                if (encode_secret_file_data(encInfo) == e_success)
                                {
                                    printf("Encoded secret file data successfully\n");
                                    if (copy_remaining_img_data(encInfo->fptr_src_image, encInfo->fptr_stego_image) == e_success)
                                    {
                                        printf("Copied remaining data successfully\n");
                                    }
                                    else
                                    {
                                        printf("Failed to copy remaining data successfully\n");
                                        return e_failure;
                                    }
                                }
                                else
                                {
                                    printf("Failed to encode secret file data\n");
                                    return e_failure;
                                }
                            }
                            else
                            {
                                printf("Failed to encode secret file size\n");
                                return e_failure;
                            }
                        }
                        else
                        {
                            printf("Failed to encode secret file extn\n");
                            return e_failure;
                        }
                    }
                    else
                    {
                        printf("Failed to encoded secret file extn size\n");
                        return e_failure;
                    }
                }
                else
                {
                    printf("Failed to encode magic string\n");
                    return e_failure;
                }
            }
            else
            {
                printf("Failed to copy bmp header\n");
                return e_failure;
            }
        }
        else
        {
            printf("Check capacity is a failure\n");
            return e_failure;
        }
    }
    else
    {
        printf("Open files is a failure\n");
        return e_failure;
    }
    return e_success;
}
