//
// Created by emerald on 11/10/20.
//

#include "fat8.h"
#include <sys/stat.h>
#include <fcntl.h>
#include <stdio.h>
#include <errno.h>
#include <string.h>

int make_fs(char* store_name) {
    // Create FS file
    int fd = creat(store_name, 0666);
    if (fd == -1) {
        perror("could not create fs");
        return -1;
    }
    return 69;
}
