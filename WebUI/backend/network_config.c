/*
 * network_config.c - Network (LAN/WiFi) and NTP configuration.
 *
 *  WiFi supports routers and mobile hotspots; encryption is normalised for
 *  OpenWrt. After save, network restart + wifi reload apply connection.
 *  See: doc/WIFI_AND_CONNECTIVITY_FLOW.md
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <stdbool.h>
#include <arpa/inet.h>
#include <sys/stat.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <dirent.h>
#include <errno.h>
#include "../utils/utils.h"

dev_conf_t dev_conf = { 0 };

/**
 * Normalise encryption to OpenWrt values (none, wep, psk, psk2) so that
 * mobile hotspot and any AP connect as per settings.
 */
static void normalise_encryption_for_openwrt(const char *in, char *out, size_t out_len)
{
	if (out == NULL || out_len == 0) return;
	out[0] = '\0';
	if (in == NULL || strlen(in) == 0) {
		strncpy(out, "none", out_len - 1);
		out[out_len - 1] = '\0';
		return;
	}
	if (strcmp(in, "psk2") == 0 || strcmp(in, "wpa2") == 0) {
		strncpy(out, "psk2", out_len - 1);
		out[out_len - 1] = '\0';
		return;
	}
	if (strcmp(in, "psk") == 0) {
		strncpy(out, "psk", out_len - 1);
		out[out_len - 1] = '\0';
		return;
	}
	if (strcmp(in, "wep") == 0) {
		strncpy(out, "wep", out_len - 1);
		out[out_len - 1] = '\0';
		return;
	}
	if (strcmp(in, "none") == 0) {
		strncpy(out, "none", out_len - 1);
		out[out_len - 1] = '\0';
		return;
	}
	/* WPA2-PSK, WPA2, etc. from UI or legacy -> psk2 (mobile hotspot typical) */
	if (strstr(in, "WPA2") != NULL || strstr(in, "wpa2") != NULL) {
		strncpy(out, "psk2", out_len - 1);
		out[out_len - 1] = '\0';
		return;
	}
	if (strstr(in, "WPA") != NULL || strstr(in, "wpa") != NULL) {
		strncpy(out, "psk", out_len - 1);
		out[out_len - 1] = '\0';
		return;
	}
	if (strstr(in, "WEP") != NULL || strstr(in, "wep") != NULL) {
		strncpy(out, "wep", out_len - 1);
		out[out_len - 1] = '\0';
		return;
	}
	strncpy(out, "psk2", out_len - 1);
	out[out_len - 1] = '\0';
}

bool update_system_lan_conf()
{
    struct sockaddr_in address = { 0 };
    char filename[64] = { 0 };
    FILE *fp = NULL;

    //Check whether the IP addresses are valid or not
    if(0 == strcmp(dev_conf.eth_mode, "static"))
    {
		if((0 == inet_pton(AF_INET, dev_conf.ip_eth, &(address.sin_addr))) ||
           (0 == inet_pton(AF_INET, dev_conf.netmask_eth, &(address.sin_addr))) ||
           (0 == inet_pton(AF_INET, dev_conf.gateway_eth, &(address.sin_addr))) ||
           (0 == inet_pton(AF_INET, dev_conf.dns_eth, &(address.sin_addr))))
		{
			printf("Invalid address to set<BR>");
			return false;
		}
    }
    if((0 == strcmp(dev_conf.wifi_stat, "enabled")) && (0 == strcmp(dev_conf.wifi_mode, "static")))
    {
		if((0 == inet_pton(AF_INET, dev_conf.ip_wifi, &(address.sin_addr))) ||
           (0 == inet_pton(AF_INET, dev_conf.netmask_wifi, &(address.sin_addr))) ||
           (0 == inet_pton(AF_INET, dev_conf.gateway_wifi, &(address.sin_addr))) ||
           (0 == inet_pton(AF_INET, dev_conf.dns_wifi, &(address.sin_addr))))
		{
			printf("Invalid address to set<BR>");
			return false;
		}
    }

    //Update the LAN configuartion file
	strcpy(filename, LAN_SYSTEM_CONF_FILE);
	strcat(filename, "_temp");
    fp = fopen(filename, "w+");
    if(NULL == fp)
    {
        return false;
    }

	fprintf(fp, "\n"
		"config interface 'loopback'\n"
		"	option ifname 'lo'\n"
		"	option proto 'static'\n"
		"	option ipaddr '127.0.0.1'\n"
		"	option netmask '255.0.0.0'\n"
		"\n"
		"config globals 'globals'\n"
		"	option ula_prefix 'fd83:d1fb:ae7f::/48'\n"
		"\n"
#if 0
        //For Enabling Wi-Fi access point mode
		"config interface 'lan'\n"
		"	option ifname 'apcli0'\n"
		"	option force_link '1'\n"
		"	option type 'bridge'\n"
		"	option proto 'static'\n"
		"	option netmask '255.255.255.0'\n"
		"	option ip6assign '60'\n"
		"	option ipaddr '192.168.100.1'\n"
		"\n"
#endif
		"config switch\n"
		"	option name 'switch0'\n"
		"	option reset '1'\n"
		"	option enable_vlan '0'\n\n"
		"config interface 'hologram'\n"
        "	option defaultroute 1\n"
        "	option device /dev/ttyUSB2\n"
        "	option apn %s\n"
        "	option service umts\n"
        "	option proto 3g\n"
        "	option pppd_options 'noipdefault'\n\n", dev_conf.gsm_apn);

    if(0 == strcmp(dev_conf.eth_mode, "static"))
    {
        fprintf(fp, "config interface 'wan'\n"
            "	option ifname 'eth0'\n"
            "	option proto 'static'\n"
            "	option ipaddr '%s'\n"
            "	option netmask '%s'\n"
            "	option gateway '%s'\n"
            "	option dns '%s'\n", dev_conf.ip_eth, dev_conf.netmask_eth, dev_conf.gateway_eth, dev_conf.dns_eth);
    }
    else
    {
        fprintf(fp, "config interface 'wan'\n"
            "	option ifname 'eth0'\n"
            "	option proto 'dhcp'\n");
    }

    if(0 == strcmp(dev_conf.wifi_stat, "enabled"))
    {
        if(0 == strcmp(dev_conf.wifi_mode, "static"))
        {
        fprintf(fp, "\nconfig interface 'wan1'\n"
            "	option ifname 'apcli0'\n"
            "	option proto 'static'\n"
            "	option ipaddr '%s'\n"
            "	option netmask '%s'\n"
            "	option gateway '%s'\n"
            "	option dns '%s'\n", dev_conf.ip_wifi, dev_conf.netmask_wifi, dev_conf.gateway_wifi, dev_conf.dns_wifi);
        }
        else
        {
			fprintf(fp,"\nconfig interface 'wan1'\n"
				"	option ifname 'apcli0'\n"
				"	option proto 'dhcp'\n");
        }
    }

    fprintf(fp, "option igmp_snooping 1\n");
    fclose(fp);
    remove(LAN_SYSTEM_CONF_FILE);
	rename(filename, LAN_SYSTEM_CONF_FILE);
    return true;
}

bool update_system_wlan_conf()
{
    char filename[64] = { 0 };
    FILE *fp = NULL;

    //Update the WLAN configuartion file
	strcpy(filename, WLAN_SYSTEM_CONF_FILE);
	strcat(filename, "_temp");
    fp = fopen(filename, "w+");
    if(NULL == fp)
    {
        return false;
    }

    fprintf(fp, "\n"
    "config wifi-device 'radio0'\n"
    "	option type 'ralink'\n"
    "	option variant 'mt7628'\n"
    "	option country 'US'\n"
    "	option hwmode '11g'\n"
    "	option htmode 'HT40'\n"
    "	option channel 'auto'\n"
    "	option device_mode 'sta'\n"
    "	option op_mode 'preference'\n");

    if(0 == strcmp(dev_conf.wifi_stat, "disabled"))
    {
        fprintf(fp, "	option disabled '0'\n"
        "\n"
        "config wifi-iface 'ap'\n"
        "	option device 'radio0'\n"
        "	option mode 'ap'\n"
        "	option network 'lan'\n"
        "	option ifname 'ra0'\n"
        "	option ssid 'XXXX'\n"
        "	option encryption 'none'\n"
        "\n"
        "config wifi-iface 'sta'\n"
        "	option mode 'sta'\n"
        "	option network 'wan'\n"
        "	option ifname 'apcli0'\n"
        "	option led 'mediatek:orange:wifi'\n"
        "	option ssid 'UplinkAp'\n"
        "	option key 'SecretKey'\n"
        "	option encryption 'psk'\n"
        "	option disabled '1'\n");
    }
    else
    {
        char enc_openwrt[8];
        normalise_encryption_for_openwrt(dev_conf.wifi_security, enc_openwrt, sizeof(enc_openwrt));

        fprintf(fp, "	option disabled '0'\n"
        "\n"
        "config wifi-iface 'ap'\n"
        "	option device 'radio0'\n"
        "	option mode 'ap'\n"
        "	option network 'lan'\n"
        "	option ifname 'ra0'\n"
        "	option ssid 'XXXX'\n"
        "	option encryption 'none'\n"
        "\n"
        "config wifi-iface 'sta'\n"
        "	option device 'radio0'\n"
        "	option mode 'sta'\n"
        "	option network 'wan1'\n"
        "	option ifname 'apcli0'\n"
        "	option led 'omega2:blue:wifi'\n"
        "	option ssid '%s'\n"
        "	option key '%s'\n"
        "	option encryption '%s'\n"
        "	option disabled '0'", dev_conf.WiFi_SSID, dev_conf.wifi_pass, enc_openwrt);

    fprintf(fp, "\n\n"
        "config wifi-config\n"
        "	option key '%s'\n"
        "	option ssid '%s'\n"
        "	option encryption '%s'\n", dev_conf.wifi_pass, dev_conf.WiFi_SSID, enc_openwrt);
    }

    fclose(fp);
    remove(WLAN_SYSTEM_CONF_FILE);
	rename(filename, WLAN_SYSTEM_CONF_FILE);
    return true;
}

bool update_system_ntp_conf()
{
	FILE *fp = NULL;
	FILE *fp_tmp = NULL;
	char *line = NULL;
	size_t len = 0;
	bool done = false;
	char file_name[128] = { 0 };
    char timezone_cmd[128] = { 0 };

	fp = fopen(NTP_SYSTEM_CONF_FILE, "r");
	if(NULL == fp)
	{
		return false;
	}

	strcat(file_name, NTP_SYSTEM_CONF_FILE);
	strcat(file_name, "_temp");

	fp_tmp = fopen(file_name,"w+");
	if(NULL == fp)
	{
		return false;
	}

	while(getline(&line,&len,fp) != EOF)
	{
		if(NULL != strstr(line,"list server"))
		{
			if(done == false)
			{
				fprintf(fp_tmp,"        list server '%s'\n", dev_conf.ntp_server);
				done = true;
			}
			else
			{
				fprintf(fp_tmp,"%s",line);
			}
		}
		else
		{
			fprintf(fp_tmp,"%s",line);
		}
	}

	fclose(fp);
	fclose(fp_tmp);

	remove(NTP_SYSTEM_CONF_FILE);
	rename(file_name, NTP_SYSTEM_CONF_FILE);

    //Chnage timezone
    sprintf(timezone_cmd, "uci set system.@system[0].timezone='%s'", dev_conf.tz_utc_offset);
    system(timezone_cmd);
    system("uci commit");

	return 0;
}

void update_system_conf_files()
{
    update_system_lan_conf();
    update_system_wlan_conf();
    update_system_ntp_conf();
}

void replace_character(char *string_ptr,char replace_char,char replace_with)
{
	int i;
  	for(i = 0; i <= strlen(string_ptr); i++)
  	{
  		if(*(string_ptr + i) == replace_char)
		{
  			*(string_ptr + i) = replace_with;
 		}
	}
}

//timezone format example : (UTC-2) Coordinated Universal Time - 02
void get_utc_offset_from_tz(char *timezone)
{
    if(NULL != strstr(timezone, "UTC"))
    {
        char *token = strtok(timezone, ")");
        if(NULL != token)
        {
            if(NULL != strstr(&(token[1]), "-"))
            {
                replace_character(&(token[1]), '-', '+');
            }
            else
            {
                replace_character(&(token[1]), '+', '-');
            }
            strcpy(dev_conf.tz_utc_offset, &(token[1]));
        }
    }
    else
    {
        //Timezone is invalid (Not UTC related)
    }
}

bool parse_ntp_conf_file()
{
    FILE *fp = NULL;
	char *line = NULL;
	char *token = NULL;
	char *start = NULL;
	size_t len = 0;

	fp = fopen(NTP_LOCAL_CONF_FILE, "r");
	if(NULL == fp)
	{
		return false;
	}

	while(getline(&line,&len,fp) != EOF)
	{
		token = strtok(line,"\n");
		while(NULL != token)
		{
            if(strstr(token,"ntp_server") != NULL)
            {
                if((start = strstr(token,":")) != NULL)
                {
                    strncpy(dev_conf.ntp_server, &start[1], strlen( &start[1]));
                }
            }
            else if(strstr(token,"tz") != NULL)
            {
                if((start = strstr(token,":")) != NULL)
                {
                    strncpy(dev_conf.timezone, &start[1], strlen( &start[1]));
                    get_utc_offset_from_tz(dev_conf.timezone);
                }
            }

            token = strtok(NULL,"\n");
        }
    }
    return true;
}

bool parse_gsm_conf_file()
{
    FILE *fp = NULL;
	char *line = NULL;
	char *token = NULL;
	char *start = NULL;
	size_t len = 0;

	fp = fopen(GSM_LOCAL_CONF_FILE, "r");
	if(NULL == fp)
	{
		return false;
	}

	while(getline(&line,&len,fp) != EOF)
	{
		token = strtok(line,"\n");
		while(NULL != token)
		{
            if(strstr(token,"gsm_apn") != NULL)
            {
                if((start = strstr(token,":")) != NULL)
                {
                    strncpy(dev_conf.gsm_apn, &start[1], strlen(&start[1]));
                }
            }
            token = strtok(NULL,"\n");
        }
    }
    return true;
}

bool parse_wlan_conf_file()
{
    FILE *fp = NULL;
	char *line = NULL;
	char *token = NULL;
	char *start = NULL;
	size_t len = 0;

	fp = fopen(WLAN_LOCAL_CONF_FILE, "r");
	if(NULL == fp)
	{
		return false;
	}

	while(getline(&line,&len,fp) != EOF)
	{
		token = strtok(line,"\n");
		while(NULL != token)
		{
            if(strstr(token,"wifi_en") != NULL)
            {
                if((start = strstr(token,":")) != NULL)
                {
                    strncpy(dev_conf.wifi_stat, &start[1], strlen( &start[1]));
                }
            }
            else if(strstr(token,"wifi_ap") != NULL)
            {
                if((start = strstr(token,":")) != NULL)
                {
                    strncpy(dev_conf.WiFi_SSID, &start[1], strlen( &start[1]));
                }
            }
            else if(strstr(token,"wifi_security") != NULL)
            {
                if((start = strstr(token,":")) != NULL)
                {
                    strncpy(dev_conf.wifi_security, &start[1], strlen( &start[1]));
                }
            }
            else if(strstr(token,"wifi_pwd") != NULL)
            {
                if((start = strstr(token,":")) != NULL)
                {
                    strncpy(dev_conf.wifi_pass, &start[1], strlen( &start[1]));
                }
            }
            else if(strstr(token,"mode_wifi") != NULL)
            {
                if((start = strstr(token,":")) != NULL)
                {
                    strncpy(dev_conf.wifi_mode, &start[1], strlen( &start[1]));
                }
            }
            else if(strstr(token,"ip_wifi") != NULL)
            {
                if((start = strstr(token,":")) != NULL)
                {
                    strncpy(dev_conf.ip_wifi, &start[1], strlen( &start[1]));
                }
            }
            else if(strstr(token,"gateway_wifi") != NULL)
            {
                if((start = strstr(token,":")) != NULL)
                {
                    strncpy(dev_conf.gateway_wifi, &start[1], strlen( &start[1]));
                }
            }
            else if(strstr(token,"dns_wifi") != NULL)
            {
                if((start = strstr(token,":")) != NULL)
                {
                    strncpy(dev_conf.dns_wifi, &start[1], strlen( &start[1]));
                }
            }
            else if(strstr(token,"netmask_wifi") != NULL)
            {
                if((start = strstr(token,":")) != NULL)
                {
                    strncpy(dev_conf.netmask_wifi, &start[1], strlen( &start[1]));
                }
            }

            token = strtok(NULL,"\n");
        }
    }
    return true;
}

bool parse_lan_conf_file()
{
    FILE *fp = NULL;
	char *line = NULL;
	char *token = NULL;
	char *start = NULL;
	size_t len = 0;

	fp = fopen(LAN_LOCAL_CONF_FILE, "r");
	if(NULL == fp)
	{
		return false;
	}

	while(getline(&line,&len,fp) != EOF)
	{
		token = strtok(line,"\n");
		while(NULL != token)
		{
            if(strstr(token,"mode_eth") != NULL)
            {
                if((start = strstr(token,":")) != NULL)
                {
                    strncpy(dev_conf.eth_mode, &start[1], strlen( &start[1]));
                }
            }
            else if(strstr(token,"ip_eth") != NULL)
            {
                if((start = strstr(token,":")) != NULL)
                {
                    strncpy(dev_conf.ip_eth, &start[1], strlen( &start[1]));
                }
            }
            else if(strstr(token,"gateway_eth") != NULL)
            {
                if((start = strstr(token,":")) != NULL)
                {
                    strncpy(dev_conf.gateway_eth, &start[1], strlen( &start[1]));
                }
            }
            else if(strstr(token,"dns_eth") != NULL)
            {
                if((start = strstr(token,":")) != NULL)
                {
                    strncpy(dev_conf.dns_eth, &start[1], strlen( &start[1]));
                }
            }
            else if(strstr(token,"netmask_eth") != NULL)
            {
                if((start = strstr(token,":")) != NULL)
                {
                    strncpy(dev_conf.netmask_eth, &start[1], strlen( &start[1]));
                }
            }

            token = strtok(NULL,"\n");
        }
    }
    return true;
}

static void update_local_conf(char *data, conf_type_t conf_type)
{
    FILE *fp = NULL;
    int mk;

	opendir(NETWORK_CONF_ROOT_DIR);
	if(ENOENT == errno)
	{
		mk = mkdir(NETWORK_CONF_ROOT_DIR, S_IRWXU | S_IRWXG | S_IRWXO | S_IXOTH);
		if(!mk)
        {
            
		}
	}

    if(LAN_CONF == conf_type)
    {
        fp = fopen(LAN_LOCAL_CONF_FILE, "w");
    }
    else if(WLAN_CONF == conf_type)
    {
        fp = fopen(WLAN_LOCAL_CONF_FILE, "w");
    }
    else if(GSM_CONF == conf_type)
    {
        fp = fopen(GSM_LOCAL_CONF_FILE, "w");
    }
    else if(NTP_CONF == conf_type)
    {
        fp = fopen(NTP_LOCAL_CONF_FILE, "w");
    }
    if(NULL != fp)
    {
        fprintf(fp, "%s", data);
        fclose(fp);
    }
}

bool parse_network_local_conf_files()
{
    parse_lan_conf_file();
    parse_wlan_conf_file();
    parse_gsm_conf_file();
    parse_ntp_conf_file();

    return true;
}

void print_parsed_configuration()
{
#if 0
    printf("Etheret mode:%s<BR>", dev_conf.eth_mode);
    printf("Etheret IP:%s<BR>", dev_conf.ip_eth);
    printf("Etheret Gateway:%s<BR>", dev_conf.gateway_eth);
    printf("Etheret Netmask:%s<BR>", dev_conf.netmask_eth);
    printf("Etheret DNS:%s<BR>", dev_conf.dns_eth);
    printf("Wi-Fi Status:%s<BR>", dev_conf.wifi_stat);
    printf("Wi-Fi mode:%s<BR>", dev_conf.wifi_mode);
    printf("Wi-Fi SSID:%s<BR>", dev_conf.WiFi_SSID);
    printf("Wi-Fi Pwd:%s<BR>", dev_conf.wifi_pass);
    printf("Wi-Fi Security:%s<BR>", dev_conf.wifi_security);
    printf("Wi-Fi IP:%s<BR>", dev_conf.ip_wifi);
    printf("Wi-Fi Netmask:%s<BR>", dev_conf.netmask_wifi);
    printf("Wi-Fi Gateway:%s<BR>", dev_conf.gateway_wifi);
    printf("Wi-Fi DNS:%s<BR>", dev_conf.dns_wifi);
    printf("NTP Server:%s<BR>", dev_conf.ntp_server);
    printf("NTP Timezone:%s<BR>", dev_conf.timezone);
#endif
}

int update_network_config(char *data)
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

    if(NULL != strstr(data, "mode_eth:"))
    {
        update_local_conf(data, LAN_CONF);
    }
    else if(NULL != strstr(data, "wifi_en:"))
    {
        update_local_conf(data, WLAN_CONF);
    }
    else if(NULL != strstr(data, "gsm_en:"))
    {
        update_local_conf(data, GSM_CONF);
    }
    else if(NULL != strstr(data, "ntp_server:"))
    {
        update_local_conf(data, NTP_CONF);
    }
    else
    {
        printf("Not authorized to access this page!");
        return 0;
    }

    if(parse_network_local_conf_files())
    {
        print_parsed_configuration();
        update_system_conf_files();
        /* Apply connection so device connects as per saved settings (WiFi/mobile hotspot, LAN) */
        system("/etc/init.d/network restart");
        system("wifi reload 2>/dev/null");
    }

    return 0;
}
