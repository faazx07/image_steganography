#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "encode.h"
#include "types.h"
#include "common.h"
#include "decode.h"
#include "colors.h"
OperationType operation_type(char * argv[])
{
    //searching for first CLA
    if(strcmp(argv[1],"-e") == 0)
    {
       //printf("Started Encoding.....");
        return e_encode;
    }
    else if(strcmp(argv[1],"-d") == 0)
    {
        //printf("Started Decoding.....");
        return e_decode;
    }
    else
    {
        //printf("Error:Unsupported type!");
        return e_unsupported;
    }
}

Status read_and_validate_encode_args(char *argv[], EncodeInfo *encInfo)
{
    //Checking the presence of .bmp extn
    if(strstr(argv[2],".bmp") == NULL)
    {
        printf(RED"\nError:Source File is of Invalid type"RESET);
        return e_failure;
    }
    //checking if extn is perfect
    else if(strcmp(strstr(argv[2],".bmp"),".bmp") == 0)
    {
        
        encInfo->src_image_fname = malloc(50*sizeof(char));
        strcpy(encInfo->src_image_fname,argv[2]);
        
    }
    //print error
    else
    {
        printf(RED"\nError:Source File is of Invalid type"RESET);
        return e_failure;
    }

    //checking second arg for .txt similar to .bmp file
    if(strstr(argv[3],".txt") == NULL)
    {
        printf(RED"\nError:Secret File is of Invalid type"RESET);
        return e_failure;
    }
    else if(strcmp((strstr(argv[3],".txt")),".txt") == 0)
    {
        encInfo->secret_fname = malloc(50 * sizeof(char));
        strcpy(encInfo->secret_fname,argv[3]);
        
    }
    //else print it is of invalid type
    else
    {
        printf(RED"\nError:Secret File is of Invalid type"RESET);
        return e_failure;
    }

    //allocatingg memory for stego_img name
    encInfo->stego_image_fname = malloc(50*sizeof(char));
    
    
    if(argv[4] != NULL)
    {
        //if user gives name for output file use that
        if(strstr(argv[4],".bmp") == NULL)
        {
            printf(RED"\nError:Output File is of Invalid type"RESET);
            return e_failure;
        }
        else if(strcmp(strstr(argv[4],".bmp"),".bmp") == 0)
        {
            strcpy(encInfo->stego_image_fname,argv[4]);
        }
        else
        {
            printf(RED"\nError:Output File is of Invalid type"RESET);
            return e_failure;
        }
    }
    else//use default name
    {
        char * def_name = "output_stego.bmp";
        strcpy(encInfo->stego_image_fname,def_name);
    }
    printf(BLUE"\nSuccefully read input parameters!"RESET);
    return e_success;
}
Status validate_input(int argc,int cod)
{
    //cod == 0 ->Encode , cod == 1 ->Decode
    if(cod == 0)//check encode param count
    {
        if(argc == 4 || argc == 5)
        {
            return e_success;
        }
        else
        {
            
            printf(RED"\nInvalid number of arguments!,USE <./a.out -e <src.bmp> <secret.txt> [output_file]>"RESET);

            return e_failure;
        }
    }
    else if(cod == 1 )//check decode param count
    {
        if(argc == 3 || argc == 4)
        {
            return e_success;
        }
        else
        {
            
            printf(RED"\nInvalid number of arguments!,USE <./a.out -d <stego.bmp> [output_file]>"RESET);

            return e_failure;
        }        
    }

}
Status do_encoding(EncodeInfo *encInfo)
{
    if(open_files(encInfo) != e_success)//opens files for read/write
    {
        printf(RED"\nFiles couldn't be opened!"RESET);
        return e_failure;
    }
    if (check_capacity(encInfo) == e_success)//checking if there is enough memory to store the secret file;
    {
        printf(GREEN"\nFile has enough capacity to store the data"RESET);


    }
    else
    {
        fprintf(stderr,RED"\n.bmp file does not have the capacity to store the secret file"RESET);
        return e_failure;
    }
    copy_bmp_header(encInfo->fptr_src_image,encInfo->fptr_stego_image);//copy first 54 bytes(HEADER)
    encode_magic_string(MAGIC_STRING,encInfo,0);//encode magic string to the output image.
    int ext_size = get_extn_size(encInfo);//get size of the extnsion of secret file

    encode_size_to_lsb(ext_size,encInfo);//encode 4 bytes(int) size to lsb of buffer[32] from src image
    encode_magic_string(".txt",encInfo,1);//using the same function to write extension
    printf(GREEN"\nSuccessfully Encoded Secret File Extension!"RESET);
    encode_size_to_lsb(encInfo->size_secret_file,encInfo);//encode size of the secret data to be fetched

    encode_secret_file_data(encInfo);//encode the secret file data
    copy_remaining_img_data(encInfo->fptr_src_image,encInfo->fptr_stego_image);//copy remaining data from src image
    return e_success;
}
Status check_capacity(EncodeInfo *encInfo)
{
    int file_s = get_file_size(encInfo->fptr_secret);
    encInfo->size_secret_file = file_s;
    if(get_image_size_for_bmp(encInfo->fptr_src_image) > 8 * (2 + 4 + 4 + 4 + file_s))
    {
        
        return e_success; 
    }
    else
    {
        return e_failure;
    }
}

uint get_file_size(FILE *fptr)
{
    uint res;
    fseek(fptr,0,SEEK_END);
    res = (uint)ftell(fptr);
    rewind(fptr);
    //printf("%d",res);
    return res;
}
Status copy_bmp_header(FILE *fptr_src_image, FILE *fptr_dest_image)
{
    rewind(fptr_dest_image);
    rewind(fptr_src_image);
    char header[54];
    fread(header,54,1,fptr_src_image);
    fwrite(header,54,1,fptr_dest_image);
    printf(GREEN"\nSuccefully Copied header from source!"RESET);
    return e_success;
}
Status encode_data_to_image(char * data, int size, FILE *fptr_src_image, FILE *fptr_stego_image)
{
    
    fwrite(data,size,1,fptr_stego_image);
    return e_success;
}
Status encode_magic_string(const char *magic_string, EncodeInfo *encInfo,int recall)
{

    int i = 0;
    char buffer[8];
    while(magic_string[i])//till the end of magic string store the characters byte by byte in output stego
    {
        
        fread(buffer,8,1,encInfo->fptr_src_image);
        encode_byte_to_lsb(magic_string[i],buffer);
        fwrite(buffer,8,1,encInfo->fptr_stego_image);
        //encode_data_to_image(buffer,8,encInfo->fptr_src_image,encInfo->fptr_stego_image);
        i++;
    }
    if(recall == 0)
        printf(GREEN"\nSuccefully wrote magic string to output file!"RESET);
    else if(recall == 1)
        printf(GREEN"\nSuccefully wrote Extension to output file!"RESET);
    return e_success;  
}
Status encode_byte_to_lsb(char data, char *image_buffer)
{
    //storing 8 bits of data in 8 bytes of data from source image
    for(int i = 0;i < 8 ; i++)
    {
        image_buffer[i] = image_buffer[i] & ~1;
        image_buffer[i] = image_buffer[i] | ((data>>i)&1);
    }
    
    return e_success;
}
int get_extn_size(EncodeInfo * encInfo)
{
    int size = 0,n = strlen(encInfo->secret_fname);
    while(encInfo->secret_fname[n - 1 - size] != '.')
    {
        size++;
    }
    
    return size + 1;
}
Status encode_size_to_lsb(int extn_size,EncodeInfo * encInfo)
{
    
    char buffer[32];
    fread(buffer,32,1,encInfo->fptr_src_image);
   
    for(int i = 0 ; i < 32 ; i++ )
    {
        buffer[i] = buffer[i] & ~1;
        buffer[i] = buffer[i] | ((extn_size>>i) & 1 );
    }
    fwrite(buffer,32,1,encInfo->fptr_stego_image);
    //encode_data_to_image(buffer,32,encInfo->fptr_src_image,encInfo->fptr_stego_image);
    printf(GREEN"\nSuccesfully encoded size"RESET);
}
Status encode_secret_file_data(EncodeInfo * encInfo)
{
    //read data from secret file byte by byte store it in lsb of src image to output stego image
    rewind(encInfo->fptr_secret);
    fread(encInfo->secret_data,encInfo->size_secret_file,1,encInfo->fptr_secret);
    char buffer[8];
    for(int i = 0 ; i < encInfo->size_secret_file ; i++ )
    {
        
        fread(buffer,8,1,encInfo->fptr_src_image);
        
        encode_byte_to_lsb(encInfo->secret_data[i],buffer);
        fwrite(buffer,8,1,encInfo->fptr_stego_image);
        //encode_data_to_image(buffer,8,encInfo->fptr_src_image,encInfo->fptr_stego_image);
    }
    printf(GREEN"\nEncoded Secret File Data"RESET);
    return e_success;
}
Status copy_remaining_img_data(FILE *fptr_src, FILE *fptr_dest)
{

    char ch;

    
    while (fread(&ch,1,1,fptr_src) == 1)//read till EOF where fread!=1
    {
        fwrite(&ch,1,1,fptr_dest);
    }
    printf(GREEN"\nSuccesfully copied remaining data"RESET);
    return e_success;
   
}
int main(int argc, char * argv[])
{
    //declaring required variables
    EncodeInfo encInfo;
    uint img_size,e_reset = e_failure , d_reset = e_failure ;
    DecodeInfo decInfo;
    //checking for presence atleast one CLA
    if(argc==1)
    {
        printf(RED"\nNot enough arguments!"RESET);
        return 0;
    }
    //check operation type
    if(operation_type(argv) == e_encode)
    {
        
        if(validate_input(argc,0) == e_failure)
        {
            printf(RED"\nInvalid number of arguments!"RESET);
            return 1;
        }
        printf(YELLOW"\nStarted encoding...."RESET);
        e_reset = read_and_validate_encode_args(argv,&encInfo);
    }
    
    else if(operation_type(argv) == e_decode)
    {

        if(validate_input(argc,1) == e_failure)
        {
            //printf(RED"\nInvalid number of arguments!,USE <./a.out -e <src.bmp> <secret.txt> [output_file]>"RESET);
            return 1;
        }
        printf(YELLOW"\nStarted decoding...."RESET);
        d_reset = read_and_validate_decode_args_d(argv,&decInfo);
    }
    else{

        fprintf(stderr,RED"\nUnsupported Operation type!,USE <-e / -d>"RESET);
    }
    //if args read succefully!Start encoding/decooding process
    if(e_reset == e_success)
    {
        
        do_encoding(&encInfo);

    }
    else if( d_reset == e_success)
    {
        do_decoding(&decInfo);
    }
  

}
