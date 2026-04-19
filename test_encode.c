/*
Name:T. MAHESH
Date:15/01/2026
Description:LSB Image Steganography
Input:./a.out -e beautiful.bmp secret.txt stego.bmp
Output:Selected encoding
       Read and validate encode arguments is a success
       ############# Started Encoding #############   
       Open files is a successfully
       width = 1024
       height = 768
       Check capacity is successfully
       Copied bmp header successfully
       Encoded magic string successfully
       Encoded secret file extn size successfully
       Encoded secret file extn successfully
       Encoded secret file size successfully
       Encoded secret file data successfully
       Copied remaining data successfully
       <--------Completed encoding-------->
Input:./a.out -d stego.bmp decoded_secret.txt
Output:Selected decoding
       Read and validate decode arguments is a success
       ############### Started Decoding ##############
       Open files is a successfully
       Decoded magic string Successfully
       Decoded file extension size Succesfully
       Decoded Secret File Extension Succesfully
       Decoded secret file size Successfully
       Decoded secret file data Succuessfully
       <---------Completed decoding--------->
*/


#include <stdio.h>
#include <string.h>
#include "encode.h"
#include "decode.h"
#include "types.h"
#include <string.h>

OperationType check_operation_type(char * argv[])
{
//function definition 
/*check the argv[1] is -e or not
if yes return e_encode
check the argv[1] is -d or not
if yes return e_code

if not both
return e_unsupported*/
    if(argv[1]!=NULL)
    {
        if(strcmp(argv[1],"-e")==0)
        {
            return e_encode;
        }
        else if(strcmp(argv[1],"-d")==0)
        {
            return e_decode;
        }
        else
        {
            return e_unsupported;
        }
    }
    else
    {
        return e_unsupported;
    }
}
int main(int argc, char *argv[])
{
    EncodeInfo encInfo;
    decodeInfo decInfo;
    /*if check_operation_type(argv) is */
    int ret=check_operation_type(argv);
    if(ret==e_encode)
    {
        if(read_and_validate_encode_args(argc,argv,&encInfo)==e_success)
        {
            printf("SUCCESS: Valid arguments for encoding\n");
            //printf the success message
        }
        else
        {
            //print the failure messege
            printf("ERROR: Invalid arguments for encoding\n");
            return 1;
        }
        do_encoding(&encInfo);
    }
    else if(ret==e_decode)
    {
        if(read_and_validate_decode_args(argc,argv,&decInfo)==d_success)
        {
            //printf the success message
            printf("SUCCESS: Valid arguments for decoding\n");
        }
        else
        {
            //print the failure messege
            printf("ERROR: Invalid arguments for decoding\n");
            return 1;
        }
        do_decoding(&decInfo);
    }
    else
    {
        printf("ERROR: Unsupported operation\n");
        return 1;
    }
    return 0;
}