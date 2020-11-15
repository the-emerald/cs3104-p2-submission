//
// Created by emerald on 11/14/20.
//

#include <stdio.h>
#include <memory.h>
#include <stdlib.h>
#include "fat8.h"

int main() {
    int e;
    printf("Test 3: Create multiple files, read/write \n");
    e = make_fs("test3.f8");
    if (e == -1) {
        perror("could not make fs");
    }

    printf("- Created FS at test3.f8\n");

    e = mount_fs("test3.f8");
    if (e == -1) {
        perror("could not mount fs");
    }

    printf("- Mounted FS\n");

    // Create file
    char name[] = "one";
    int fd = fs_create(name);
    if (fd == -1) {
        return -1;
    }
    printf("- Created empty file 'one' with FD %u\n", e);

    // Write
    char content[] = "This sentence makes you breathe manually!";

    e = fs_write(fd, content, strlen(content) + 1);
    if (e == -1) {
        return -1;
    }

    printf("- Written text to %u\n", fd);


    // Create file 2
    char name2[] = "two";
    int fd2 = fs_create(name2);
    if (fd2 == -1) {
        return -1;
    }
    printf("- Created empty file 'two' with FD %u\n", fd2);

    // Write
    char content2[] = "cat cat cat cat cat";

    e = fs_write(fd2, content2, strlen(content2) + 1);
    if (e == -1) {
        return -1;
    }

    printf("- Written text to %u\n", fd2);

    e = fs_lseek(fd, -1 * sizeof(content));
    if (e == -1) {
        return -1;
    }
    printf("- Seeked %u to 0\n", fd);

    // Read
    char* contentCmp = calloc(sizeof(char), sizeof(content));

    e = fs_read(fd, contentCmp, strlen(content) + 1);
    if (e == -1) {
        return -1;
    }
    printf("- Read from %u\n", fd);

    printf("IN:  %s\n", content);
    printf("OUT: %s\n", contentCmp);

    // -----

    e = fs_lseek(fd2, -1 * sizeof(content2));
    if (e == -1) {
        return -1;
    }
    printf("- Seeked %u to 0\n", fd2);

    // Read 2
    char* contentCmp2 = calloc(sizeof(char), sizeof(content2));

    e = fs_read(fd2, contentCmp2, strlen(content2) + 1);
    if (e == -1) {
        return -1;
    }
    printf("- Read from %u\n", fd2);

    printf("IN:  %s\n", content2);
    printf("OUT: %s\n", contentCmp2);


    e = fs_close(fd);
    if (e == -1) {
        return -1;
    }
    printf("- Closed file %u\n", e);

//    fs_visualise();

    // Check sizes
    e = fs_filesize(name);
    if (e == -1) {
        return -1;
    }
    printf("- File size of 'one' is %u\n", e);

    e = fs_filesize(name2);
    if (e == -1) {
        return -1;
    }
    printf("- File size of 'two' is %u\n", e);

    e = umount_fs();
    if (e == -1) {
        perror("could not umount fs");
    }

    printf("- Unmounted FS\n");

    free(contentCmp);
    free(contentCmp2);
}