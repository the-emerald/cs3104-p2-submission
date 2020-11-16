//
// Created by emerald on 11/14/20.
//

#include <stdio.h>
#include <memory.h>
#include <stdlib.h>
#include "fat8.h"

int main() {
    int e;
    printf("Test 10: Out of space\n");
    e = make_fs("test10.f8");
    if (e == -1) {
        perror("could not make fs");
    }

    printf("- Created FS at test10.f8\n");

    e = mount_fs("test10.f8");
    if (e == -1) {
        perror("could not mount fs");
    }

    printf("- Mounted FS\n");

    // Make a test file
    char name[] = "one";
    int fd = fs_create(name);
    if (fd == -1) {
        return -1;
    }
    printf("- Created file 'one'.\n");

    char* random = calloc(sizeof(char), 5000);
    fgets(random, 5000, stdin);

//    printf("%s", random);

    e = fs_write(fd, random, strlen(random) + 1);

    fs_visualise();
    if (e == -1) {
        return -1;
    }

    printf("- Copied excessively large file into %u\n", fd);


    e = umount_fs();
    if (e == -1) {
        perror("could not umount fs");
    }

    printf("- Unmounted FS\n");

//    free(checkTwo);
//    free(checkThree);
}