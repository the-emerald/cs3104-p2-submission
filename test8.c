//
// Created by emerald on 11/14/20.
//

#include <stdio.h>
#include <memory.h>
#include <stdlib.h>
#include "fat8.h"

int main() {
    int e;
    printf("Test 8: Failing 1\n");
    e = make_fs("test8.f8");
    if (e == -1) {
        perror("could not make fs");
    }

    e = mount_fs("THIS_DOES_NOT_EXIST.f8");
    if (e == -1) {
        printf("- FS 'THIS_DOES_NOT_EXIST.f8' could not be opened\n");
    }

    printf("- Created FS at test8.f8\n");

    e = mount_fs("test8.f8");
    if (e == -1) {
        perror("could not mount fs");
    }

    printf("- Mounted FS\n");

    // Fill up the root directory
    char name[] = "1";
    for (int i = 1; i <= MAX_ENTRIES; i++) {
        name[0] = (char) i;
        e = fs_create(name);
        if (e == -1) {
            return -1;
        }
    }

    char fail[] = "fail";
    int fdF = fs_create(fail);
    if (fdF == -1) {
        printf("- Unable to create file as expected.\n");
    }

    char dne[] = "nonexistent_file";
    e = fs_delete(dne);
    if (e == -1) {
        printf("- File '%s' cannot be deleted\n", dne);
    }

    e = fs_open(dne, 1);
    if (e == -1) {
        printf("- File '%s' cannot be opened\n", dne);
    }

    e = fs_filesize(dne);
    if (e == -1) {
        printf("- File '%s' has no file size\n", dne);
    }

    e = fs_close(999);
    if (e == -1) {
        printf("- FD 999 cannot be closed\n");
    }

    e = umount_fs();
    if (e == -1) {
        perror("could not umount fs");
    }

    printf("- Unmounted FS\n");

//    free(checkTwo);
//    free(checkThree);
}