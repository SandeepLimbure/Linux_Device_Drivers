#include <linux/module.h>
#include <linux/moduleparam.h>
#include <linux/init.h>
#include <linux/kernel.h>
#include <linux/errno.h>

static char* student_name = "World";
module_param(student_name, charp, 0444);   

static int __init student_init(void)
{
	pr_info("Hello %s, Welcome to Linux Kernel Programming!\n",student_name);
	return 0;
}

static void __exit student_exit(void)
{
	pr_info("hello_student : Bye Linux Kernel.");
}

module_init(student_init);

module_exit(student_exit);

MODULE_LICENSE("GPL");

MODULE_DESCRIPTION("Assignment 1");

MODULE_AUTHOR("SANDEEP");
