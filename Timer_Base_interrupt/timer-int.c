#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/fs.h>
#include <linux/of.h>
#include <linux/gpio/consumer.h>
#include <linux/io.h>
#include <linux/device.h>
#include <linux/timer.h>
#include <linux/platform_device.h>
#include <linux/miscdevice.h>




struct TimerKernelsturct {
     struct gpio_desc *led_gpiod;
     struct timer_list KernelTimerHandler;
     int s_BlinkPeriod;
};


static struct TimerKernelsturct *tdev;



struct miscdevice timerIrqMiscDevice = {
    .minor =  MISC_DYNAMIC_MINOR,
    .name = "TimerIrq"
};

static ssize_t set_period(struct device *dev,struct device_attribute *attr,const char *buf,size_t count)
{
    long period_value = 0;
    if (kstrtol(buf, 10, &period_value) < 0)

        return -EINVAL;
    if (period_value < 10)

        return -EINVAL;
    tdev->s_BlinkPeriod = period_value;
    return count;
}

static DEVICE_ATTR(period, S_IWUSR, NULL, set_period);

static void timer_Irq_CallBack_function (struct timer_list *data) {

    static int val  = 0;
    pr_info("Timer Irq Callback Funtion Invoked \n");
    gpiod_set_value(tdev->led_gpiod,val);
    val ^= 1;
    mod_timer(&tdev->KernelTimerHandler, jiffies + msecs_to_jiffies(tdev->s_BlinkPeriod));
    pr_info("Gpio Value %d \n",val);
    pr_info("Timer Irq Callback Funtion Exitied \n");
}

static int __init timerIntprobe (struct platform_device *pdev) {

    int ret_Val;

    pr_info("Timer Interrupt Probe Entry \n");


    tdev = devm_kzalloc(&pdev->dev, sizeof(*tdev), GFP_KERNEL);

    if(!tdev) {
        pr_err("Kernel Memory Allocation Failed \n");
        return -ENOMEM;
    }

    tdev->s_BlinkPeriod = 1000;

    tdev->led_gpiod = gpiod_get(&pdev->dev,"led",GPIOD_OUT_LOW);

    if (IS_ERR(tdev->led_gpiod)) {
        pr_err("Failed to get LED GPIO\n");
        return PTR_ERR(tdev->led_gpiod);
    }

    timer_setup(&tdev->KernelTimerHandler,timer_Irq_CallBack_function,0);

    mod_timer(&tdev->KernelTimerHandler,jiffies + msecs_to_jiffies(tdev->s_BlinkPeriod));

    ret_Val = device_create_file(&(pdev->dev),&dev_attr_period);

    if(ret_Val != 0) {
        pr_err("Failed to create the device File in /sys/\n");
        return ret_Val;
    }

    ret_Val =  misc_register(&timerIrqMiscDevice);
    if(ret_Val != 0) {
        pr_err("Failed to Register the Misc Device \n");
        return ret_Val;
    }

    pr_info("Timer IRQ Device Minnor Number %d \n",timerIrqMiscDevice.minor);

    return 0;
}


static int __exit timerIntremove (struct platform_device *pdev) {
    pr_info("Timer Interrupt Remove Entry \n");
    
    misc_deregister(&timerIrqMiscDevice);
    device_remove_file(&(pdev->dev),&dev_attr_period);
    del_timer(&tdev->KernelTimerHandler);
    pr_info("Timer Interrupt Remove Exit \n");
    return 0;
}

const struct of_device_id timerIrqOfTable[] = {
    {.compatible = "mano,timerIrqled"},
    {},
};

struct platform_driver timerIrq = {
    .probe = timerIntprobe,
    .remove = timerIntremove,
    .driver = {
        .name = "TimerLed",
        .owner = THIS_MODULE,
        .of_match_table = timerIrqOfTable,
    }
};


module_platform_driver(timerIrq);

MODULE_LICENSE("GPL");

