#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "decode.h"
#include "types.h"
#include "common.h"
#include "colors.h"
#define MAX_FNAME 100
Status read_and_validate_decode_args_d(char *argv[], DecodeInfo *decInfo)
{
    //check and validate args for decode
    if(strstr(argv[2],".bmp") == NULL)
    {
        printf(RED"\nError:Source File is of Invalid type"RESET);
        return e_failure;
    }
    else if(strcmp(strstr(argv[2],".bmp"),".bmp") == 0)
    {
        
        decInfo->stego_image_fname = malloc(50*sizeof(char));
        strcpy(decInfo->stego_image_fname,argv[2]);
        
    }
    
    else
    {
        printf(RED"\nError:Source File is of Invalid type"RESET);
        return e_failure;
    }
    
    //if user has specified a name save in that name
    if(argv[3] != NULL)
    {
        
        if(strstr(argv[3],".") != NULL)
        {
            strcpy(decInfo->output_file_name,strtok(argv[3],"."));

        }
        else
        {
            strcpy(decInfo->output_file_name,argv[3]);

        }
 
    }
    else//save in default name
    {
        char * def_name = "output_secret";
        strcpy(decInfo->output_file_name,def_name);
    }
    printf(GREEN"\nSuccefully read input decode parameters!"RESET);
    return e_success;
}
Status do_decoding(DecodeInfo *decInfo)//start the decoding process
{
   
    if(open_files_d(decInfo,0) == e_success)//open the src image in read mode
    {
        printf(GREEN"\nOpened the Src image for decoding!"RESET);
    }
    decode_magic_string(MAGIC_STRING,decInfo);//decode magic string fro the src image
   
    if(decode_secret_file_extn(decInfo->extn_secret_file,decInfo) == e_success) printf(GREEN"\nSuccesfully decoded secret file extension!"RESET);
    if(decode_size_from_lsb(decInfo) == e_success) printf(GREEN"\nSuccesfully decoded secret file data size!"RESET);
    if(open_files_d(decInfo,1) == e_success) printf(GREEN"\nSuccesfully Opened output secret file!"RESET);
    if(decode_secret_file_data(decInfo) == e_success) printf(GREEN"\nSuccesfully decoded secret data!"RESET);
    if(write_to_output_file(decInfo) == e_success);printf(GREEN"\nSuccesfully saved secret data to "MAGENTA"%s!"RESET,decInfo->f_file_name);


}
Status open_files_d(DecodeInfo * decInfo,int rw)
{
    //open the files according to the parameters of user 
    if(rw == 0)
    {
        decInfo->fptr_stego_image = fopen(decInfo->stego_image_fname,"r");
        // Do Error handling
        if (decInfo->fptr_stego_image == NULL)
        {
            perror("fopen");
            fprintf(stderr, "ERROR: Unable to open file %s\n", decInfo->stego_image_fname);

            return e_failure;
        }
        
        return e_success;
    }
    else if(rw == 1)
    {
        char f_filename[MAX_FNAME];//full name of output file
        strcpy(f_filename,decInfo->output_file_name);//copy file name
        strcat(f_filename,decInfo->extn_secret_file);//concat file name with extn
        strcpy(decInfo->f_file_name,f_filename);//save the fie name to struct
        decInfo->fptr_secret = fopen(f_filename, "w");
        // Do Error handling
        if (decInfo->fptr_secret == NULL)
        {
            perror("fopen");
            fprintf(stderr, "ERROR: Unable to open file %s\n", decInfo->f_file_name);

            return e_failure;
        }
        return e_success;

    }
}

Status decode_magic_string(char *magic_string, DecodeInfo *decInfo)
{
    //read n number of bytes after header and search for magic string
    int l = strlen(magic_string),i = 0;
    char magic_s[l+1],buffer[8];
    //skip first 54 bytes
    fseek(decInfo->fptr_stego_image,54,SEEK_SET);
    while(magic_string[i])
    {
        fread(buffer,8,1,decInfo->fptr_stego_image);
        magic_s[i] = decode_byte_from_lsb(buffer);
        i++;
    }
    magic_s[i] = '\0';
    
    if(strcmp(magic_string,magic_s) == 0)
    {
        printf(GREEN"\nSuccesfully found Magic String"RESET);
        return e_success;
    }
    else
    {
        printf(RED"\nMagic String not found!"RESET);
        return e_failure;
    }


}
char decode_byte_from_lsb(char * data)
{
    // fetch 8 bytes from image and combine last bits to get the byte
    unsigned char ch = 0;
    for(int i = 0 ;i < 8 ; i++)
    {
        ch|= (data[i] & 1)<<i;
    }
    return ch;// return the byte
}
Status decode_secret_file_extn(char *file_extn, DecodeInfo *decInfo)
{
    int ext_size = get_extn_size_d(decInfo);//returns the extn size from src image
    //res = 8 * ext_size;
    char buffer[8];
    int i;
    for(i = 0 ; i < ext_size ; i++)// reads size of extn size to get extn and save it decInfo structure
    {
        fread(buffer,8,1,decInfo->fptr_stego_image);
        decInfo->extn_secret_file[i] = decode_byte_from_lsb(buffer);
    }
    decInfo->extn_secret_file[i] = '\0';
    return e_success;
    
}

int get_extn_size_d(DecodeInfo *decInfo)
{
    char buffer[32];
    int size = 0;
    fread(buffer,32,1,decInfo->fptr_stego_image);
    for(int i = 0 ; i < 32 ; i++)
    {
        size |= (buffer[i] & 1) << i;
    }
    
    return size;
}
Status decode_size_from_lsb(DecodeInfo *decInfo)
{
    //fetch 32 bytes and search last bits to get int value size
    char buffer[32];
    int size = 0;
    fread(buffer,32,1,decInfo->fptr_stego_image);
    for(int i = 0 ; i < 32 ; i++)
    {
        size |= (buffer[i] & 1) << i;
    }
    decInfo->size_secret_file = size;
    
    return e_success;
}

Status decode_secret_file_data(DecodeInfo *decInfo)
{
    //search size of file times and fetch each byte and store it in structure
    char buffer[8];
    int i;
    for(i = 0 ; i < decInfo->size_secret_file ; i++)
    {
        fread(buffer,8,1,decInfo->fptr_stego_image);
        decInfo->secret_data[i] = decode_byte_from_lsb(buffer);
        
    }
    decInfo->secret_data[i] = '\0';
    fclose(decInfo->fptr_stego_image);
    
    return e_success;
}
Status write_to_output_file(DecodeInfo * decInfo)
{
    //write the data in struct to output file
    rewind(decInfo->fptr_secret);
    int i = 0;
    fwrite(decInfo->secret_data,1,decInfo->size_secret_file,decInfo->fptr_secret);
    fclose(decInfo->fptr_secret);

    return e_success;
    
}