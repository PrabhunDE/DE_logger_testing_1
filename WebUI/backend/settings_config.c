#include <stdio.h>
#include <stdlib.h>
#include <dirent.h>
#include <sys/stat.h>
#include <errno.h>
#include <string.h>
#include "../utils/utils.h"

static void update_local_conf(char *data, conf_type_t conf_type)
{
    FILE *fp = NULL;
    int mk;

	opendir(SETTINGS_CONF_ROOT_DIR);
	if(ENOENT == errno)
	{
		mk = mkdir(SETTINGS_CONF_ROOT_DIR, S_IRWXU | S_IRWXG | S_IRWXO | S_IXOTH);
		if(!mk)
        {
            
		}
	}

    if(HTTP_CONF == conf_type)
    {
        fp = fopen(HTTP_LOCAL_CONF_FILE, "w");
    }
    else if(MQTT_CONF == conf_type)
    {
        fp = fopen(MQTT_LOCAL_CONF_FILE, "w");
    }
    else if(DEVICE_CONF == conf_type)
    {
        fp = fopen(DEVICE_LOCAL_CONF_FILE, "w");
    }

    if(NULL != fp)
    {
        fprintf(fp, "%s", data);
        fclose(fp);
    }
}

int update_settings_config(char *data)
{
	int mk;

	opendir(CONF_ROOT_DIR);
	if(ENOENT == errno)
	{
		mk = mkdir(CONF_ROOT_DIR, S_IRWXU | S_IRWXG | S_IRWXO | S_IXOTH);
		if(!mk)
        {
            //folder created
		}
	}

   	replace(data, ",", "\n");
   	replace(data, "=", ":");

    if(NULL != strstr(data, "http_en:"))
    {
        update_local_conf(data, HTTP_CONF);
    }
    else if(NULL != strstr(data, "mqtt_en:"))
    {
        update_local_conf(data, MQTT_CONF);
    }
    else if(NULL != strstr(data, "interval:"))
    {
        update_local_conf(data, DEVICE_CONF);
        /* Restart DEDatalogger application to reload the new configuration */
        system("/etc/init.d/DEDatalogger restart &");
    }
    else
    {
        printf("Not authorized to access this page!");
        return 1;
    }

    return 0;
}