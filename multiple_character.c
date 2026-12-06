#include <linux/module.h>
#include <linux/init.h>
#include <linux/fs.h>
#include <linux/kdev_t.h>
#include <linux/kernel.h>

#define DEVICE_COUNT 5

static dev_t first_device;

static int __init my_init(void)
{
    int ret;
    dev_t current_device;
    
    ret = alloc_chrdev_region(&first_device,5,DEVICE_COUNT,"first_char_device");
    
    if(ret < 0)
    {
       return 0;
    }
    
    for(int i = 0;i < DEVICE_COUNT;i++)
    {
       current_device = first_device + i;
       
       pr_info("Character_device : Device : %d | MAJOR : %u | MINOR : %u\n",i ,MAJOR(current_device),MINOR(current_device));
    }
    
    return 0;
}

static void __exit my_exit(void)
{
    unregister_chrdev_region(first_device,DEVICE_COUNT);
    pr_info("Character_device : device number released.\n");
}

module_init(my_init);

module_exit(my_exit);

MODULE_LICENSE("GPL");
