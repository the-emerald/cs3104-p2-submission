//
// Created by emerald on 11/14/20.
//

#include <stdio.h>
#include <memory.h>
#include <stdlib.h>
#include "fat8.h"

int main() {
    int e;
    printf("Test 7: Fragmentation test \n");
    e = make_fs("test7.f8");
    if (e == -1) {
        perror("could not make fs");
    }

    printf("- Created FS at test7.f8\n");

    e = mount_fs("test7.f8");
    if (e == -1) {
        perror("could not mount fs");
    }

    printf("- Mounted FS\n");

    // Do file 1
    char one[] = "one";
    int fd = fs_create(one);
    if (fd == -1) {
        return -1;
    }
    printf("- Created empty file 'one' with FD %u\n", fd);

    char textOne[] = "XxXxXxXxXxXxXxXxXxXxXxXxXxXxXxXxXxXxXxXxXxXxXxXxXxXxXxXxXxXxXxXxXxXxXxXxXxXxXxXx";

    e = fs_write(fd, textOne, sizeof(textOne));
    if (e == -1) {
        return -1;
    }

    printf("- Written text to %u\n", fd);


    // Do file 2
    char two[] = "two";
    int fd2 = fs_create(two);
    if (fd2 == -1) {
        return -1;
    }
    printf("- Created empty file 'two' with FD %u\n", fd2);

    char textTwo[] = "YyYyYyYyYyYyYyYyYyYyYyYyYyYyYy";
    e = fs_write(fd2, textTwo, sizeof(textTwo));
    if (e == -1) {
        return -1;
    }
    printf("- Written text to %u\n", fd2);


    // Do file 3
    char three[] = "three";
    int fd3 = fs_create(three);
    if (fd3 == -1) {
        return -1;
    }
    printf("- Created empty file 'three' with FD %u\n", fd3);

    char textThree[] = "ZzZzZzZzZzZzZzZzZzZzZzZzZzZzZzZzZzZzZzZzZzZzZzZzZzZzZzZzZzZzZzZzZzZzZzZzZzZzZzZzZzZzZzZzZzZzZzZzZzZzZzZzZzZzZzZzZzZzZzZzZzZzZzZzZz";
    e = fs_write(fd3, textThree, sizeof(textThree));
    if (e == -1) {
        return -1;
    }

    printf("- Written text to %u\n", fd3);

//    fs_visualise();

    // Close file 2, delete it
    e = fs_close(fd2);
    if (e == -1) {
        return -1;
    }
    e = fs_delete(two);
    if (e == -1) {
        return -1;
    }

    printf("- Deleted %u\n", fd3);


    // Do file 4
    char four[] = "four";
    int fd4 = fs_create(four);
    if (fd4 == -1) {
        return -1;
    }
    printf("- Created empty file 'four' with FD %u\n", fd4);

    char textFour[] = "RrRrRrRrRrRrRrRrRrRrRrRrRrRrRrRrRrRrRrRrRrRrRrRrRrRrRrRrRrRrRrRrRrRrRrRrRrRrRrRrRrRrRrRrRrRrRrRrRrRrRrRrRrRrRrRrRrRr";
    e = fs_write(fd4, textFour, sizeof(textFour));
    if (e == -1) {
        return -1;
    }

    printf("- Written text to %u\n", fd4);

    e = umount_fs();
    if (e == -1) {
        perror("could not umount fs");
    }

    printf("- Unmounted FS\n");

//    free(checkTwo);
//    free(checkThree);
}