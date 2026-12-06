#include <linux/module.h>				
#include <linux/hrtimer.h>


struct demo_device
{
	int my_device;
	int count;
	struct hrtimer hrt;
	ktime_t interval;
};

static struct demo_device demo;

static enum hrtimer_restart timer_callback(struct hrtimer *my_timer)
{
	struct demo_device *dev = container_of(my_timer, struct demo_device, hrt);

    dev->count++;
    pr_info("tick %d\n", dev->count);

    hrtimer_forward_now(my_timer, dev->interval);
    
    return HRTIMER_RESTART;
}

static int __init my_init(void)
{
	demo.my_device = 1;
	
	demo.count = 0;
	
	demo.interval = ms_to_ktime(1000);
	
	hrtimer_init(&demo.hrt, CLOCK_MONOTONIC, HRTIMER_MODE_REL);
	demo.hrt.function = timer_callback;   
	
	hrtimer_start(&demo.hrt, demo.interval,HRTIMER_MODE_REL);
	
	return 0;
}

static void __exit my_exit(void)
{
	hrtimer_cancel(&demo.hrt);
}


module_init(my_init);
module_exit(my_exit);

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("High precision timer.");
MODULE_AUTHOR("SANDY");
