#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <string.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <errno.h>

#define FIFO_PATH "/tmp/file_transfer_fifo"
#define BUFFER_SIZE 1024

int main(int argc, char *argv[])
{
    if (argc != 3)
    {
        fprintf(stderr, "Usage: %s <source_file> <destination_file>\n", argv[0]);
        return EXIT_FAILURE;
    }

    char *src = argv[1];
    char *dst = argv[2];

    // Create FIFO if it does not exist
    if (mkfifo(FIFO_PATH, 0666) == -1)
    {
        if (errno != EEXIST)
        {
            perror("mkfifo failed");
            return EXIT_FAILURE;
        }
    }

    pid_t pid = fork();
    if (pid < 0)
    {
        perror("fork failed");
        return EXIT_FAILURE;
    }

    if (pid == 0)
    {
        // Child process: Reader (reads from FIFO, writes to destination file)
        int fd_fifo = open(FIFO_PATH, O_RDONLY);
        if (fd_fifo == -1)
        {
            perror("Child: open FIFO for reading failed");
            _exit(EXIT_FAILURE);
        }

        int fd_dst = open(dst, O_CREAT | O_WRONLY | O_TRUNC, 0666);
        if (fd_dst == -1)
        {
            perror("Child: open destination file failed");
            close(fd_fifo);
            _exit(EXIT_FAILURE);
        }

        char buffer[BUFFER_SIZE];
        ssize_t n;
        while ((n = read(fd_fifo, buffer, sizeof(buffer))) > 0)
        {
            if (write(fd_dst, buffer, n) != n)
            {
                perror("Child: write to destination failed");
                close(fd_fifo);
                close(fd_dst);
                _exit(EXIT_FAILURE);
            }
        }

        if (n == -1)
        {
            perror("Child: read from FIFO failed");
        }
        else
        {
            printf("Child: File received successfully!\n");
        }

        close(fd_fifo);
        close(fd_dst);
        _exit(EXIT_SUCCESS);
    }
    else
    {
        // Parent process: Writer (reads from source file, writes to FIFO)
        int fd_fifo = open(FIFO_PATH, O_WRONLY);
        if (fd_fifo == -1)
        {
            perror("Parent: open FIFO for writing failed");
            return EXIT_FAILURE;
        }

        int fd_src = open(src, O_RDONLY);
        if (fd_src == -1)
        {
            perror("Parent: open source file failed");
            close(fd_fifo);
            return EXIT_FAILURE;
        }

        char buffer[BUFFER_SIZE];
        ssize_t n;
        while ((n = read(fd_src, buffer, sizeof(buffer))) > 0)
        {
            if (write(fd_fifo, buffer, n) != n)
            {
                perror("Parent: write to FIFO failed");
                close(fd_fifo);
                close(fd_src);
                return EXIT_FAILURE;
            }
        }

        if (n == -1)
        {
            perror("Parent: read source file failed");
        }
        else
        {
            printf("Parent: File sent successfully!\n");
        }

        close(fd_fifo);
        close(fd_src);
        wait(NULL);        // Wait for child to finish
        unlink(FIFO_PATH); // Remove FIFO
    }

    return EXIT_SUCCESS;
}
