#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/fs.h>
#include <linux/cdev.h>
#include <linux/device.h>
#include <linux/slab.h>
#include <linux/uaccess.h>
#include <linux/string.h>

#define DEVICE_NAME "mychardev"
#define CLASS_NAME  "mychar"
#define BUFFER_SIZE 256

struct chardev_data {
    char buffer[BUFFER_SIZE];
    size_t data_len;
    struct cdev cdev;
};

static int major_num;
static struct class *device_class = NULL;
static struct device *device_obj = NULL;
static struct chardev_data *dev_data = NULL;

static int dev_open(struct inode *inode, struct file *file)
{
    struct chardev_data *data = container_of(inode->i_cdev, struct chardev_data, cdev);
    file->private_data = data;
    pr_info("chardev: device opened\n");
    return 0;
}

static ssize_t dev_read(struct file *file, char __user *user_buf, size_t count, loff_t *off)
{
    struct chardev_data *data = file->private_data;
    size_t to_read;
    int ret;

    if (*off >= data->data_len) {
        return 0;
    }
    to_read = count < (data->data_len - *off) ? count : (data->data_len - *off);
    ret = copy_to_user(user_buf, data->buffer + *off, to_read);
    if (ret) {
        pr_err("chardev: copy_to_user failed\n");
        return -EFAULT;
    }
    *off += to_read;
    pr_info("chardev: read %zu bytes\n", to_read);
    return to_read;
}

static ssize_t dev_write(struct file *file, const char __user *user_buf, size_t count, loff_t *off)
{
    struct chardev_data *data = file->private_data;
    size_t to_write = count < BUFFER_SIZE - 1 ? count : BUFFER_SIZE - 1;
    int ret;

    if (to_write == 0) {
        return -ENOSPC;
    }
    ret = copy_from_user(data->buffer, user_buf, to_write);
    if (ret) {
        pr_err("chardev: copy_from_user failed\n");
        return -EFAULT;
    }
    data->buffer[to_write] = '\0';
    data->data_len = to_write;
    *off = 0;
    pr_info("chardev: wrote %zu bytes: %s\n", to_write, data->buffer);
    return to_write;
}

static int dev_release(struct inode *inode, struct file *file)
{
    pr_info("chardev: device closed\n");
    return 0;
}

static struct file_operations fops = {
    .owner   = THIS_MODULE,
    .open    = dev_open,
    .read    = dev_read,
    .write   = dev_write,
    .release = dev_release,
};

static int __init chardev_init(void)
{
    dev_t dev_num;
    int ret;

    ret = alloc_chrdev_region(&dev_num, 0, 1, DEVICE_NAME);
    if (ret < 0) {
        pr_err("chardev: alloc_chrdev_region failed\n");
        return ret;
    }
    major_num = MAJOR(dev_num);
    pr_info("chardev: registered major number %d\n", major_num);

    dev_data = kmalloc(sizeof(struct chardev_data), GFP_KERNEL);
    if (!dev_data) {
        pr_err("chardev: kmalloc failed\n");
        unregister_chrdev_region(dev_num, 1);
        return -ENOMEM;
    }
    memset(dev_data->buffer, 0, BUFFER_SIZE);
    dev_data->data_len = 0;

    cdev_init(&dev_data->cdev, &fops);
    dev_data->cdev.owner = THIS_MODULE;
    ret = cdev_add(&dev_data->cdev, dev_num, 1);
    if (ret < 0) {
        pr_err("chardev: cdev_add failed\n");
        kfree(dev_data);
        unregister_chrdev_region(dev_num, 1);
        return ret;
    }

    device_class = class_create(THIS_MODULE, CLASS_NAME);
    if (IS_ERR(device_class)) {
        pr_err("chardev: class_create failed\n");
        cdev_del(&dev_data->cdev);
        kfree(dev_data);
        unregister_chrdev_region(dev_num, 1);
        return PTR_ERR(device_class);
    }

    device_obj = device_create(device_class, NULL, dev_num, NULL, DEVICE_NAME);
    if (IS_ERR(device_obj)) {
        pr_err("chardev: device_create failed\n");
        class_destroy(device_class);
        cdev_del(&dev_data->cdev);
        kfree(dev_data);
        unregister_chrdev_region(dev_num, 1);
        return PTR_ERR(device_obj);
    }

    pr_info("chardev: module loaded successfully\n");
    return 0;
}

static void __exit chardev_exit(void)
{
    dev_t dev_num = MKDEV(major_num, 0);
    device_destroy(device_class, dev_num);
    class_destroy(device_class);
    cdev_del(&dev_data->cdev);
    kfree(dev_data);
    unregister_chrdev_region(dev_num, 1);
    pr_info("chardev: module unloaded\n");
}

module_init(chardev_init);
module_exit(chardev_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Your Name");
MODULE_DESCRIPTION("A simple character device driver");
