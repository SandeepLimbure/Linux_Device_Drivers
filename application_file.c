#include <stdio.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include "ioctl.h"

#define DEVICE_PATH "/dev/beginner"

int main(void)
{
    char write_buff[64] = "Application Code from user.\n";
    char read_buff[64];
    char read_buff1[64];
    char read_buff2[64];

    int fp = open(DEVICE_PATH, O_RDWR);
    if (fp < 0) {
        perror("error opening file");
        return 0;
    }

    /* First read */
    ssize_t read_bytes = read(fp, read_buff, sizeof(read_buff));
    if (!read_bytes) 
    { 
    	perror("read failed"); 
    }
    printf("Read %zd bytes: %s\n", read_bytes, read_buff);

    /* Write */
    ssize_t written = write(fp, write_buff, strlen(write_buff));
    if (written < 0) 
    { 
    	perror("write failed"); 
    }
    printf("Wrote %zd bytes.\n", written);

    /* Rewind and read all */
    lseek(fp, 0, SEEK_SET);
    ssize_t read_bytes1 = read(fp, read_buff1, sizeof(read_buff1));
    if (!read_bytes1) 
    { 
    	perror("read2 failed"); 
    }
    printf("Read %zd bytes: %s\n", read_bytes1, read_buff1);

    /* ioctl: get length */
   
    unsigned int length;
    int res = ioctl(fp, BEGINNER_GET_BUFF_LENGTH, &length);
    if (res < 0)
        perror("ioctl GET_LEN");
    else
        printf("ioctl: buffer length = %u\n", length);
    

    /* ioctl: flush */
    
    res = ioctl(fp, BEGINNER_FLUSH_BUFF, 0);
    if (res < 0)
        perror("ioctl FLUSH");
    else
        printf("ioctl: buffer flushed.\n");
        
    ssize_t read_bytes2 = read(fp, read_buff2, sizeof(read_buff1));
    printf("Read %zd bytes.\n", read_bytes2);
    

    /* ioctl: write a message */
    
    char msg[64] = "Message written from ioctl.\n";
    res = ioctl(fp, BEGINNER_WRITE_TO_BUFF, msg);
    if (res < 0)
        perror("ioctl WRITE");
    else
        printf("ioctl: wrote \"%s\" (res=%d)\n", msg, res);
   
    close(fp);
    return 0;
}   
