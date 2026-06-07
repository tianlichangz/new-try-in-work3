#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>

#define DEVICE_PATH "/dev/mychardev"
#define BUFFER_SIZE 256

int main()
{
    int fd;
    char write_buf[BUFFER_SIZE];
    char read_buf[BUFFER_SIZE];
    ssize_t ret;

    fd = open(DEVICE_PATH, O_RDWR);
    if (fd < 0) {
        perror("open device failed");
        return 1;
    }

    printf("Enter a string to write: ");
    fgets(write_buf, BUFFER_SIZE, stdin);
    write_buf[strcspn(write_buf, "\n")] = '\0';

    ret = write(fd, write_buf, strlen(write_buf));
    if (ret < 0) {
        perror("write failed");
        close(fd);
        return 1;
    }
    printf("Wrote %ld bytes\n", ret);

    memset(read_buf, 0, BUFFER_SIZE);
    ret = read(fd, read_buf, BUFFER_SIZE);
    if (ret < 0) {
        perror("read failed");
        close(fd);
        return 1;
    }
    printf("Read %ld bytes: %s\n", ret, read_buf);

    close(fd);
    return 0;
}
