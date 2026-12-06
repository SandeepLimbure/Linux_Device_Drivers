#include <linux/module.h>				
#include <linux/timer.h>
#include <linux/jiffies.h>
#include <linux/timer.h>


struct demo_device
{
	int my_device;
	int count;
	struct timer_list device_timer;
};

static struct demo_device demo;

static void timer_callback(struct timer_list *timer)
{
	struct demo_device *dev = container_of(timer, struct demo_device, device_timer);

	mod_timer(&dev->device_timer, jiffies+msecs_to_jiffies(500));
	
	
    pr_info("device : %d || tick :  %d\n",dev->my_device, ++dev->count);
}

static int __init my_init(void)
{
	demo.my_device = 1;
	
	timer_setup(&demo.device_timer,timer_callback,0);
	
	mod_timer(&demo.device_timer,jiffies+msecs_to_jiffies(500));
	
	return 0;
}

static void __exit my_exit(void)
{
	timer_delete_sync(&demo.device_timer);
}


module_init(my_init);
module_exit(my_exit);

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("Low precision timer.");
MODULE_AUTHOR("SANDY");
