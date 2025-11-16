#include <termios.h>
#include <unistd.h>
#include <stdio.h>
#include <fcntl.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <errno.h>
#include <string.h>
#include <libgen.h>

// The flow is to open serial port,
// set termios, open file, read file, write it to serial port, close file...
// drain serial, close serial, exit.

void usage(char *arg0)
{
    printf("Usage:\n");
    printf("\t%s tty filename\n", arg0);
    printf("\n");
    printf("where tty is a serial device connected to development board\n");
    printf("filename is a file sent over tty\n");
}

void print_termios(struct termios *tt)
{
    printf("termios got\n");
    printf("c_iflag: %8.8x\n", tt->c_iflag);
    printf("c_oflag: %8.8x\n", tt->c_oflag);
    printf("c_lflag: %8.8x\n", tt->c_lflag);
    printf("c_cflag: %8.8x\n", tt->c_cflag);
    printf("c_ispeed: %8.8x\n", tt->c_ispeed);
    printf("c_ospeed: %8.8x\n", tt->c_ospeed);
    printf("\n");
}

void main(int argc, char **argv)
{
    int file_fd, tty_fd, ret, bytes_read, bytes_sent, i;
    struct termios termios;
    struct stat stat;
    unsigned char buff[1024];
    char *path, *base;
    //
    // check params
    //
    if (argc != 3)
    {
        usage(argv[0]);
        exit(1);
    }
    path = strdup(argv[2]);
    base = basename(path);
    if (strlen(base) > 16 || strlen(base) < 1)
    {
        errno = ENAMETOOLONG;
        perror(argv[2]);
        exit(2);
    }
    tty_fd = open(argv[1], O_WRONLY | O_NOCTTY);
    if (tty_fd < 0)
    {
        perror(argv[1]);
        exit(3);
    }
    ret = tcgetattr(tty_fd, &termios);
    if (ret < 0)
    {
        perror(argv[1]);
        exit(4);
    }
    print_termios(&termios);
//    cfmakeraw(&termios);
    cfsetspeed(&termios, B115200);
    termios.c_iflag &= ~(IGNBRK | BRKINT | PARMRK | INPCK | ISTRIP | INLCR | IGNCR | ICRNL | IXON | IXOFF | OPOST | IUCLC | IXANY | IMAXBEL | IEXTEN);
    termios.c_iflag |= IGNPAR;
//    termios.c_iflag &= ~IGNPAR;
    termios.c_oflag &= ~ONLCR;
    termios.c_lflag &= ~(ECHO | ECHOE | ECHOK |  ISIG | ICANON | ECHOCTL | ECHOKE);
    termios.c_cflag &= ~(CSTOPB | PARENB | PARODD | HUPCL | CRTSCTS);
    termios.c_cflag |= CLOCAL;

    for (i = 0 ; i < NCCS; i++) {
        termios.c_cc[i] = _POSIX_VDISABLE;
    }
    print_termios(&termios);
    ret = tcflush(tty_fd, TCIOFLUSH);
    if (ret < 0)
    {
        perror(argv[1]);
        exit(5);
    }
    ret = tcsetattr(tty_fd, TCSANOW, &termios);
    if (ret < 0)
    {
        perror(argv[1]);
        exit(6);
    }
    file_fd = open(argv[2], O_RDONLY);
    if (file_fd < 0)
    {
        perror(argv[2]);
        exit(7);
    }
    ret = fstat(file_fd, &stat);
    if (ret < 0)
    {
        perror(argv[2]);
        exit(8);
    }
    if (stat.st_mode & S_IFMT != S_IFREG)
    { // regular file
        errno = EBADF;
        perror(argv[2]);
        exit(9);
    }
    if (stat.st_size > 0x8000)
    { // 32 kB
        errno = EFBIG;
        perror(argv[2]);
        exit(10);
    }
    //
    // transfer file data...
    //
    bytes_read = 0;
    bytes_sent = 0;
    while (bytes_read < stat.st_size)
    {
        int rd, wr;
        rd = read(file_fd, buff, 1024);
        printf("read %d\n", rd);
        if (rd < 0)
        {
            perror(argv[2]);
            exit(13);
        }
        bytes_read += rd;
        wr = write(tty_fd, buff, rd);
        printf("sent %d\n", wr);
        if (wr < 0)
        {
            perror(argv[1]);
            exit(14);
        }
        bytes_sent += wr;
    }
    printf("Succesfully read %d and sent %d bytes\n", bytes_read, bytes_sent);
    //
    // we are all done...
    //
    tcdrain(tty_fd);
    ret = tcflush(tty_fd, TCIFLUSH);
    if (ret < 0)
    {
        perror(argv[1]);
        exit(15);
    }
    //
    // stty invokes tcgetattr...
    //
    tcgetattr(tty_fd, &termios);
    //
    close(file_fd);
    close(tty_fd);
    exit(0);
}
