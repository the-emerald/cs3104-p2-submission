//
// Created by emerald on 11/14/20.
//

#include <stdio.h>
#include <memory.h>
#include <stdlib.h>
#include "fat8.h"

int main() {
    int e;
    printf("Test 6: File deletion \n");
    e = make_fs("test6.f8");
    if (e == -1) {
        perror("could not make fs");
    }

    printf("- Created FS at test6.f8\n");

    e = mount_fs("test6.f8");
    if (e == -1) {
        perror("could not mount fs");
    }

    printf("- Mounted FS\n");

    // Create file
    char one[] = "one";
    int fd = fs_create(one);
    if (fd == -1) {
        return -1;
    }
    printf("- Created empty file 'one' with FD %u\n", fd);

    char two[] = "two";
    int fd2 = fs_create(two);
    if (fd2 == -1) {
        return -1;
    }

    printf("- Created empty file 'two' with FD %u\n", fd2);

    // Write
    char textOne[] = "the chemical element of atomic number 13, a light silvery-grey metal.";

    e = fs_write(fd, textOne, sizeof(textOne));
    if (e == -1) {
        return -1;
    }

    printf("- Written text to %u\n", fd);

    // Write
    char textTwo[] = "a bright green precious stone consisting of a chromium-rich variety of beryl.";


    e = fs_write(fd2, textTwo, sizeof(textTwo));
    if (e == -1) {
        return -1;
    }

    printf("- Written text to %u\n", fd2);


    e = fs_close(fd);
    if (e == -1) {
        return -1;
    }
    printf("- Closed file %u\n", e);

    e = fs_delete(one);
    if (e == -1) {
        return -1;
    }

    printf("- Deleted file 'one'\n");

    char three[] = "three";
    int fd3 = fs_create(three);
    if (fd3 == -1) {
        return -1;
    }

    printf("- Created empty file 'three' with FD %u\n", fd3);

    char textThree[] = "Lorem ipsum dolor sit amet, consectetur adipiscing elit. Aenean a nibh ut nulla sodales sodales. Class aptent taciti sociosqu ad litora torquent per conubia nostra, per inceptos himenaeos. Mauris euismod luctus tempor. Integer eleifend consequat malesuada. Quisque gravida massa ut nibh tincidunt, in posuere ante rutrum.";

    e = fs_write(fd3, textThree, sizeof(textThree));
    if (e == -1) {
        return -1;
    }

    printf("- Written text to %u\n", fd3);

//    fs_visualise();

    // Rewind
    e = fs_lseek(fd2, -1 * sizeof(textTwo));
    if (e == -1) {
        return -1;
    }
    printf("- Rewind %u to beginning\n", fd2);

    // Read
    char* checkTwo = calloc(sizeof(char), sizeof(textTwo));
    e = fs_read(fd2, checkTwo, sizeof(textTwo));
    if (e == -1) {
        return -1;
    }

    printf("- Read from %u\n", fd2);
    printf("OUT: %s\n", checkTwo);

    // Rewind
    e = fs_lseek(fd3, -1 * sizeof(textThree));
    if (e == -1) {
        return -1;
    }
    printf("- Rewind %u to beginning\n", fd3);

    char* checkThree = calloc(sizeof(char), sizeof(textThree));
    e = fs_read(fd3, checkThree, sizeof(textThree));
    if (e == -1) {
        return -1;
    }

    printf("- Read from %u\n", fd3);
    printf("OUT: %s\n", checkThree);

    e = umount_fs();
    if (e == -1) {
        perror("could not umount fs");
    }

    printf("- Unmounted FS\n");

    free(checkTwo);
    free(checkThree);
}