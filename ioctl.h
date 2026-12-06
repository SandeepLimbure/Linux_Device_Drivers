/* beginner_ioctl.h  — shared between kernel module and userspace */
#ifndef BEGINNER_IOCTL_H
#define BEGINNER_IOCTL_H

#ifdef __KERNEL__
#include <linux/ioctl.h>      /* kernel-side _IOR, _IOW, _IO */
typedef __u32 u32;
#else
#include <sys/ioctl.h>         /* userspace-side _IOR, _IOW, _IO */
#include <stdint.h>
typedef uint32_t u32;
#endif 

#define MAGIC_NUMBER  'K'

#define BEGINNER_GET_BUFF_LENGTH   _IOR(MAGIC_NUMBER, 1, u32)
#define BEGINNER_WRITE_TO_BUFF     _IOW(MAGIC_NUMBER, 2, char[64])
#define BEGINNER_FLUSH_BUFF        _IO(MAGIC_NUMBER, 3)

#endif   
