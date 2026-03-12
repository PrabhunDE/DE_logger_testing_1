/*
 * mb_read_write.c
 *
 *  Created on: 31-Dec-2021
 *      Author: innostech
 */

#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>

int main()
{
    FILE *fp = NULL;
    uint8_t data = 0;
    size_t ret = 0;
    char tar_cmd[256] = { 0 };

	printf("%s%c%c","Content-Type:text/html;charset=iso-8859-1",13,10);
    printf("Content-Disposition: attachment; filename=\"Datalog.tar\"\n\n");
    snprintf(tar_cmd, sizeof(tar_cmd), "tar -cf /tmp/Datalog.tar -C /mnt/mmcblk0p1 Datalog");
    system(tar_cmd);

    fp = fopen("/tmp/Datalog.tar", "r");
    if(NULL != fp)
    {
        while (!feof(fp))
        {
            ret = fread(&data, sizeof(data), 1, fp);
            fwrite(&data, ret, 1, stdout);
        }
        fclose(fp);
    }

	return 0;
}