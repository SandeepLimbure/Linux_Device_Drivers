#include <linux/module.h>		//  Module entry points and parameters
#include <linux/fs.h>			//  File objects
#include <linux/cdev.h>			//  struct cdev, cdev_init(), cdev_add(), cdev_del()
#include <linux/device.h>		//  class_create(), device_create(), class_destroy(), device_destroy()
#include <linux/err.h>			//  IS_ERR, PTR_ERR
#include <linux/container_of.h> //  Recover device object address
#include <linux/slab.h>			//  Allocate free memory
#include <linux/uaccess.h>		//  copy across the user space - uninterrupted access
#include <linux/string.h>		//  using memset
#include "ioctl.h"

#define DEVICE_NAME "beginner"
#define CLASS_NAME "beginner_class"

#define CAPACITY 64 //  Maximum bytes in one section

static bool fail_open; //  Default value is false

struct demo_device
{
	dev_t number;		   //  Denotes Major and minor numbers
	struct cdev cdev;	   //  Character device object
	struct class *class;   //  Model class during init
	struct device *device; //  Model device during init
	bool fail_open;		   //  Test behaviour OPTIONAL!!
};

static struct demo_device demo;

struct session
{
	struct demo_device *owner; //  Device associated with per open stage
	size_t length;			   //  Valid length data
	u8 data[CAPACITY];		   //  Binary byte. Not a NULL terminated string
};

/**********************************************************
				   File Operations
***********************************************************/
static int my_open(struct inode *inode, struct file *file)
{
	struct session *s; // This will point to open allocation

	struct demo_device *dev;

	static const char initial[] = "Hello from Kernel.\n";

	dev = container_of(inode->i_cdev, struct demo_device, cdev);

	if (file->f_flags & (O_APPEND | O_TRUNC))
	{
		return -EINVAL;
	}
	if (dev->fail_open)
	{
		return -ENOMEM;
	}

	s = kzalloc(sizeof(*s), GFP_KERNEL); // allocate and zero (GFP_KERNEL = 0)

	if (!s)
	{
		return -ENOMEM;
	}

	memcpy(s->data, initial, sizeof(initial) - 1);
	s->length = sizeof(initial) - 1;
	s->owner = dev;
	file->private_data = s;
	return 0;
}

static int my_release(struct inode *inode, struct file *file)
{
	kfree(file->private_data);
	file->private_data = NULL;
	return 0;
}

static ssize_t my_read(struct file *file, char __user *buf, size_t count, loff_t *ppos)
{
	struct session *s = file->private_data;
	size_t pos, available, wanted, copied;

	if (!count)
	{
		return 0;
	}

	if (*ppos < 0)
	{
		return -EINVAL;
	}
	if (*ppos >= s->length)
	{
		return 0;
	}

	pos = (size_t)*ppos;
	available = s->length - pos;
	wanted = min(count, available);
	copied = wanted - copy_to_user(buf, s->data + pos, wanted);
	if (!copied)
	{
		return -EFAULT;
	}
	*ppos += copied;
	return copied;
}

static ssize_t my_write(struct file *file, const char __user *buf, size_t count, loff_t *ppos)
{
	struct session *s = file->private_data;
	u8 temporary[CAPACITY];
	size_t pos, available, wanted, copied;

	if (file->f_flags & O_APPEND)
	{
		return -EINVAL;
	}

	if (*ppos < 0)
	{
		return -EINVAL;
	}

	if (*ppos >= CAPACITY)
	{
		return -ENOSPC;
	}

	pos = (size_t)*ppos;
	available = CAPACITY - pos;
	wanted = min(count, available);
	copied = wanted - copy_from_user(temporary, buf, wanted);
	if (copied < 0)
	{
		printk("That error\n");
		return -EFAULT;
	}
	memcpy(s->data + pos, temporary, copied);
	*ppos += copied;
	if (*ppos > s->length)
	{
		s->length = *ppos;
	}
	return copied;
}

static loff_t my_seek(struct file *file, loff_t offset, int whence)
{
	struct session *s = file->private_data;
	loff_t max_pos = CAPACITY - 1;
	loff_t result;

	switch (whence)
	{
	case SEEK_SET:
		result = offset;
		break;
	case SEEK_CUR:
		result = file->f_pos + (offset);
		break;
	case SEEK_END:
		result = s->length + (offset);
		break;
	default:
		return -EINVAL;
	}

	if (result < 0 || result > max_pos)
	{
		return -EINVAL;
	}

	file->f_pos = result;
	return result;
}

static long my_ioctl(struct file *file, unsigned int cmd, unsigned long arg)
{
	struct session *s = file->private_data;

	switch (cmd)
	{
	case BEGINNER_GET_BUFF_LENGTH:
	{
		unsigned int len = (unsigned int)s->length;
		if (copy_to_user((unsigned int __user *)arg, &len, sizeof(len)))
			return -EFAULT;
		return 0;
	}

	case BEGINNER_WRITE_TO_BUFF:
	{
		char msg[64];
		if (copy_from_user(msg, (char __user *)arg, sizeof(msg)))
			return -EFAULT;
		msg[sizeof(msg) - 1] = '\0';

		size_t len = strlen(msg);
		if (len >= CAPACITY)
			return -ENOSPC;

		memcpy(s->data, msg, len);
		s->length = len;
		pr_info("ioctl write: %s (len %zu)\n", msg, len);
		return (long)len;
	}

	case BEGINNER_FLUSH_BUFF:
		memset(s->data, 0, CAPACITY);
		s->length = 0;
		return 0;

	default:
		return -ENOTTY;
	}
}

/* The calling of  file operations with the help of callback design pattern.*/
static const struct file_operations demo_operations = {
	.owner = THIS_MODULE,
	.open = my_open,
	.release = my_release,
	.read = my_read,
	.write = my_write,
	.llseek = my_seek,
	.unlocked_ioctl = my_ioctl};

static int __init my_init(void)
{
	int ret;

	demo.fail_open = fail_open; // Initialize callback-visible state

	/*Allocate one device - MAJOR and MINOR numbers */
	ret = alloc_chrdev_region(&demo.number, 0, 1, DEVICE_NAME);

	if (ret < 0)
	{
		return ret;
	}

	/* For communicating with user space we need to initialize and
	 * register the character device.*/

	/*Initialize cdev structure and associate it with the drivers
	 *file operation structure and saves data to inode structure.
	 *It does not register the character device only initiates it. */
	cdev_init(&demo.cdev, &demo_operations);
	demo.cdev.owner = THIS_MODULE;

	/* Register the initialized character device with kernel's character
	 * device subsystem and associates it with a range of device number.*/
	ret = cdev_add(&demo.cdev, demo.number, 1);

	if (ret < 0)
	{
		goto err_numbers;
	}

	demo.class = class_create(CLASS_NAME);

	if (IS_ERR(demo.class))
	{
		ret = PTR_ERR(demo.class);
		goto err_cdev;
	}

	demo.device = device_create(demo.class, NULL, demo.number, &demo, DEVICE_NAME);

	if (IS_ERR(demo.device))
	{
		ret = PTR_ERR(demo.device);
		goto err_class;
	}

	pr_info("beginner : register major %u and minor %u\n", MAJOR(demo.number), MINOR(demo.number));

	return 0;

err_class:
	class_destroy(demo.class);
err_cdev:
	cdev_del(&demo.cdev);

err_numbers:
	unregister_chrdev_region(demo.number, 1);
	return ret;
}

static void __exit my_exit(void)
{
	device_destroy(demo.class, demo.number);
	class_destroy(demo.class);
	cdev_del(&demo.cdev);
	unregister_chrdev_region(demo.number, 1);
	pr_info("beginner : cleanup complete.\n");
}

module_init(my_init);
module_exit(my_exit);

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("Manual cdev registration and file operation implementation");
MODULE_AUTHOR("SANDY");
