#include <linux/module.h>
#include <linux/init.h>
#include <linux/moduleparam.h>
#include <linux/kernel.h>
#include <linux/errno.h>


static int marksArray[5] = {40,40,40,40,40};
static int count = 5;
static int total_marks = 0;
static int average_marks = 0;
static int highest_marks = 0;
static int lowest_marks = 100;
static int passed_students = 0;
static int avg_fraction = 0;


module_param_array(marksArray,int,&count,0644);

static int __init marks_init(void)
{
	if(count <= 0 || count > 5)
	{
		pr_err("hello marks : Atleast one mark is supplied.");
		return -EINVAL;
	}
	int i;
	
	for(i = 0;i<count;i++)
	{
		if(marksArray[i] < 0  || marksArray[i] > 100)
		{
			pr_err("hello marks:Enter valid Marks.");
			return -EINVAL;
		}
	}
	
	for(i = 0;i<count;i++)
	{
		if(marksArray[i] > highest_marks)
		{
			highest_marks = marksArray[i];
		}
		if(marksArray[i] < lowest_marks)
		{
			lowest_marks = marksArray[i];
		}
		if(marksArray[i] >= 40)
		{
			passed_students++;
		}
		total_marks += marksArray[i];
	}
	
	average_marks = total_marks / count;
	avg_fraction = (total_marks%count)*10/5;
	
	pr_info("highest marks : %d || lowest marks : %d || total marks : %d || average marks : %d.%d || total student passed : %d\n",highest_marks,lowest_marks,total_marks,average_marks,avg_fraction,passed_students);
	
	return 0;
}

static void __exit marks_exit(void)
{
	pr_info("hello marks : Bye from Linux Kernel.");
}

module_init(marks_init);

module_exit(marks_exit);

MODULE_LICENSE("GPL");

MODULE_DESCRIPTION("Assignment 02");

MODULE_AUTHOR("SANDEEP");

