/*
 * config.c - Web UI configuration (Network, Settings, etc.).
 *
 *  WiFi scan normalises encryption for routers and mobile hotspots (WPA2/PSK etc.).
 *  See: doc/WIFI_AND_CONNECTIVITY_FLOW.md
 */
#define _GNU_SOURCE

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdlib.h>
#include <stdbool.h>
#include <ctype.h>
#include "../css/style.h"
#include "../js/script.h"
#include "../utils/utils.h"
#include "../backend/cJSON.h"

void include_modbus_html(char *data);
void include_analog_channel_html();
void include_device_info_html();
void include_peripheral_html();
void include_file_dwnld_html();
void include_wifi_list_popup();
void include_tz_datalist();
void open_network_div(dev_conf_t *conf);
void open_settings_div(dev_conf_t *conf);
void restore_configuration(dev_conf_t *config);
void scan_wifi();

/**
 * Normalise scan encryption string to OpenWrt format for compatibility with
 * mobile hotspots and all APs. Returns one of: "none", "wep", "psk", "psk2".
 */
static void normalise_wifi_encryption(const char *enc_in, char *enc_out, size_t out_len)
{
	char buf[32];
	size_t j;

	if (enc_out == NULL || out_len == 0)
		return;
	enc_out[0] = '\0';
	if (enc_in == NULL || strlen(enc_in) == 0) {
		strncpy(enc_out, "none", out_len - 1);
		enc_out[out_len - 1] = '\0';
		return;
	}
	j = 0;
	while (enc_in[j] != '\0' && j < sizeof(buf) - 1)
		buf[j] = (char)tolower((unsigned char)enc_in[j++]);
	buf[j] = '\0';

	/* WPA2-PSK, WPA2, WPA2-Personal, WPA/WPA2 -> psk2 (mobile hotspot typical) */
	if (strstr(buf, "wpa2") != NULL) {
		strncpy(enc_out, "psk2", out_len - 1);
		enc_out[out_len - 1] = '\0';
		return;
	}
	if (strstr(buf, "wpa") != NULL) {
		strncpy(enc_out, "psk", out_len - 1);
		enc_out[out_len - 1] = '\0';
		return;
	}
	if (strstr(buf, "wep") != NULL) {
		strncpy(enc_out, "wep", out_len - 1);
		enc_out[out_len - 1] = '\0';
		return;
	}
	if (strstr(buf, "open") != NULL || strstr(buf, "none") != NULL) {
		strncpy(enc_out, "none", out_len - 1);
		enc_out[out_len - 1] = '\0';
		return;
	}
	/* Default: treat unknown as WPA2 (common for mobile hotspots) */
	strncpy(enc_out, "psk2", out_len - 1);
	enc_out[out_len - 1] = '\0';
}
bool mb_rw_enabled();
int update_network_config(char *data);
int update_settings_config(char *data);
int update_peripheral_config(char *data);
int update_analog_config(char *data);
int add_new_mb_device(char *data);
int add_mb_user_config_devices(char *data);
int manage_mb_devices(char *data);
int run_modbus_rw_cmd(char *data);
void reboot_device();

form_action_type_t get_page_invokation_type(char *data);

wifi_ap_info_t *wifi_ap_info[32] = { NULL };

int main()
{
	char *lenstr;
	char input[MAXINPUT] = { 0 };
	char data[MAXINPUT] = { 0 };
	long len = 0;
	dev_conf_t conf = { 0 };
	form_action_type_t action_type = FORM_ACTION_UNKNOWN;

	printf("%s%c%c\n","Content-Type:text/html;charset=iso-8859-1",13,10);

	lenstr = getenv("CONTENT_LENGTH");

	if(lenstr == NULL || sscanf(lenstr,"%ld",&len)!=1 || len > MAXLEN)
	{

	}
	else
	{
		fread(input, 1, len+1, stdin);
		unencode(input, input+len, data);
   		replace(data, "&", ",");
		//printf("%s", data);
	}

	action_type = get_page_invokation_type(data);

	if(FORM_ACTION_UNKNOWN == action_type)
	{
		printf("Error in invocation");
		return 0;
	}
	else if(FORM_ACTION_LOGIN == action_type)
	{
		//Nothing to do
	}
	else if((FORM_ACTION_LAN_UPDATE == action_type) || (FORM_ACTION_WLAN_UPDATE == action_type) ||
	    	(FORM_ACTION_GSM_UPDATE == action_type) || (FORM_ACTION_NTP_UPDATE == action_type))
	{
		update_network_config(data);
	}
	else if((FORM_ACTION_HTTP_UPDATE == action_type) || (FORM_ACTION_MQTT_UPDATE == action_type) ||
		    (FORM_ACTION_DEV_SETTINGS_UPDATE == action_type))
	{
		update_settings_config(data);
	}
	else if((FORM_ACTION_PERIPHERAL_UPDATE_RELAY == action_type) ||
			(FORM_ACTION_PERIPHERAL_UPDATE_USB == action_type) ||
			(FORM_ACTION_PERIPHERAL_UPDATE_RS232 == action_type) ||
			(FORM_ACTION_PERIPHERAL_UPDATE_DIGITAL == action_type))
	{
		update_peripheral_config(data);
	}
	else if((FORM_ACTION_ANALOG_UPDATE_0_10_V == action_type) ||
			(FORM_ACTION_ANALOG_UPDATE_4_20_mA == action_type))
	{
		update_analog_config(data);
	}
	else if(FORM_ACTION_MODBUS_DEV_UPDATE == action_type)
	{
		add_new_mb_device(data);
	}
	else if(FORM_ACTION_MODBUS_USER_CONFIG == action_type)
	{
		add_mb_user_config_devices(data);
	}
	else if((FORM_ACTION_MODBUS_DEV_DELETE == action_type) || (FORM_ACTION_MODBUS_DEV_SWAP_STATUS == action_type))
	{
		manage_mb_devices(data);
	}
	else if(FORM_ACTION_MODBUS_RW_RESP == action_type)
	{
		run_modbus_rw_cmd(data);
	}
	else if(FORM_ACTION_WIFI_SCAN_OPEN == action_type)
	{
		scan_wifi();
	}

	printf("<html>");
	printf("<head>");
	printf("<title>Distributed Energy</title>");

	printf("<link rel=\"icon\" href=\"../images/logo.png\">");
	
	include_config_page_css();
	include_config_page_js(data, action_type);
	restore_configuration(&conf);

	printf("</head>");

	printf("<script>");
	printf("window.location.hash=\"device-conf\";");
	printf("window.location.hash=\"Again-Device-conf\";");
	printf("window.onhashchange=function(){window.location.hash=\"device-conf\";}");
	printf("</script>");

	printf("<body onload = initPage();>");

	printf("<form action='login.cgi' id=\"login_btn_form\" method='POST'>");
	printf("<div class=\"tabhead\">");
    printf("<img src=\"../images/logo.png\" style='margin-top:3px;margin-left:5px;width:71px;height:54px;position:absolute;'>");
	printf("<div id='mainHead'>REMOTE SOLAR MONITORING SYSTEM</div>");
	printf("<div style=\"padding-left: 707px;margin-top: 24px;float: left;\">");
	printf("<span style=\"font-weight: bold;\" id=\"datetimes\"></span>");
	printf("</div>");
	printf("<input type=\"hidden\" id=\"reboot_flag\" name=\"reboot_flag\" value=\"nil\">");
	printf("<button type=\"submit\" title=\"Logout\" name='LogoutUser' style=\"width:59px;margin-left:83px;margin-top:4px;height:51;position:absolute;\"><i class=\"fa fa-sign-out-alt fa-2x blackiconcolor\" aria-hidden=\"true\"></i></button>");
	printf("<button type=\"button\" name=\"reboot\" title=\"Reboot\" style=\"width:59px;margin-left:21px;margin-top:4px;height:51;position:absolute;\"><i class=\"fa fa-undo fa-2x blackiconcolor\" aria-hidden=\"true\" onclick=\"rebootDev();\"></i></button>");
	printf("</div>");
	printf("</form>");

	printf("<div class=\"tab\">");
	printf("<button class=\"tablinks\" onclick=\"openTab(event, 'Network', 0)\">Network</button>");
	printf("<button class=\"tablinks\" onclick=\"openTab(event, 'Modbus', 4)\">Modbus</button>");
	printf("<button class=\"tablinks\" onclick=\"openTab(event, 'Analog', 7)\">Analog</button>");
	printf("<button class=\"tablinks\" onclick=\"openTab(event, 'Peripheral', 9)\">Peripheral</button>");
	printf("<button class=\"tablinks\" onclick=\"openTab(event, 'Settings', 12)\">Settings</button>");
	printf("<button class=\"tablinks\" onclick=\"openTab(event, 'Download', 15)\">Download</button>");
	printf("<button class=\"tablinks\" onclick=\"openTab(event, 'Info', 16)\">Info</button>");
	printf("</div>");

	open_network_div(&conf);
	include_modbus_html(data);
	include_analog_channel_html();
	include_peripheral_html();
	open_settings_div(&conf);
	include_file_dwnld_html();
	include_device_info_html();
	return 0;
}

void open_network_div(dev_conf_t *conf)
{
	//Network Tab 
	printf("<div id=\"Network\" class=\"tabcontent\">");
	printf("<div class=\"subtab\">");
	printf("<button class=\"subtablinks\" style=\"width: 25%%\" onclick=\"openSubTab(event, 'lan')\">LAN</button>");
	printf("<button class=\"subtablinks\" style=\"width: 25%%\" onclick=\"openSubTab(event, 'wlan')\">WLAN</button>");
	printf("<button class=\"subtablinks\" style=\"width: 25%%\" onclick=\"openSubTab(event, 'gsm')\">GSM</button>");
	printf("<button class=\"subtablinks\" style=\"width: 25%%\" onclick=\"openSubTab(event, 'ntp')\">Time</button>");
	printf("</div>");

	//LAN subtab
	printf("<div id=\"lan\" class=\"subtabcontent\">");
	printf("<form action=\"config.cgi\" id=\"lan_form\" name=\"lan_form\" method=\"POST\" onsubmit=\"submitNeedsRebootWarning();\">");
	printf("<h3>LAN</h3>");
	printf("<p>Configure IP address, DNS, Gateway and subnet mask. Click Save and then reboot the device to take effect</p><BR>");
	printf("<table style=\"width:450px\">");
	printf("<tr>");
	printf("<td style=\"width:250px\">");
	printf("Protocol");
	printf("</td>");
	printf("<td style=\"width:200px\">");
	printf("<select title=\"mode_eth\" id=\"mode_eth\" name=\"mode_eth\" onChange=changetextbox();>");
	if(strcmp(conf->eth_mode,"static") == 0)
	{
		printf("<option selected value=\"static\">Static</option>");
		printf("<option value=\"dhcp\">DHCP</option>");
	}
	else
	{
		printf("<option value=\"static\">Static</option>");
		printf("<option selected value=\"dhcp\">DHCP</option>");
	}
	printf("</select>");
	printf("</td>");
	printf("</tr>");
	printf("<tr>");
	printf("<td>");
	printf("IP");
	printf("</td>");
	printf("<td>");
	printf("<input id=\"ip_eth\" required pattern=\"^[1-9]{1}[0-9]{0,2}\\.([0-9]{1,3}\\.){2}[0-9]{1,3}$\" maxlength='15' name=\"ip_eth\" value=\"%s\" onChange=\"warningIPchange();\">",conf->ip_eth);
	printf("</td>");
	printf("</tr>");
	printf("<tr>");
	printf("<td>");
	printf("Gateway");
	printf("</td>");
	printf("<td>");
	printf("<input id=\"gateway_eth\" required pattern=\"^[1-9]{1}[0-9]{1,2}\\.([0-9]{1,3}\\.){2}[0-9]{1,3}$\" maxlength='15' name=\"gateway_eth\" value=\"%s\">",conf->gateway_eth);
	printf("</td>");
	printf("</tr>");
	printf("<tr>");
	printf("<td>");
	printf("DNS");
	printf("</td>");
	printf("<td>");
	printf("<input id=\"dns_eth\" required pattern=\"^[1-9]{1}[0-9]{1,2}\\.([0-9]{1,3}\\.){2}[0-9]{1,3}$\" maxlength='15' name=\"dns_eth\" value=\"%s\">",conf->dns_eth);
	printf("</td>");
	printf("</tr>");
	printf("<tr>");
	printf("<td>");
	printf("Netmask");
	printf("</td>");
	printf("<td>");
	printf("<input id=\"netmask_eth\" required pattern=\"^[1-9]{1}[0-9]{1,2}\\.([0-9]{1,3}\\.){2}[0-9]{1,3}$\" maxlength='15' name=\"netmask_eth\" value=\"%s\">",conf->netmask_eth);
	printf("</td>");
	printf("</tr>");
	printf("</table>");
	printf("<br>");
	printf("&ensp;&ensp;&ensp;&ensp;&ensp;&ensp;&ensp;&ensp;&ensp;&ensp;&ensp;&ensp;&ensp;&ensp;&ensp;&ensp;&ensp;&ensp;&ensp;&ensp;&ensp;");
	printf("<input type=\"submit\" value=\"Save\" style=\"width: 80px\">");
	printf("</form>");
	printf("</form>");
	printf("</div>");

	//WLAN subtab
	printf("<div id=\"wlan\" class=\"subtabcontent\">");
	printf("<form action=\"config.cgi\" id=\"wlan_form\" name=\"wlan_form\" method=\"POST\" onsubmit=\"submitNeedsRebootWarning();\">");
	printf("<h3>Wireless LAN</h3>");
	printf("<p>This page is used to configure the parameters for WLAN clients which may connect to your Access Point. \
	 WiFi supports routers and mobile hotspots. Use DHCP when using a mobile hotspot.</p><BR>");
	printf("<table style=\"width:450px\">");
	printf("<tr>");
	printf("<td style=\"width:250px\">");
	printf("WiFi Status");
	printf("</td>");
	printf("<td style=\"width:200px\">");
	printf("<select title=\"enable wifi\" id=\"wifi_en\" name=\"wifi_en\" onChange=\"changetextbox();\">");
	if(strcmp(conf->wifi_stat,"enabled") == 0)
	{
		printf("<option selected value=\"enabled\">Enable</option>");
		printf("<option value=\"disabled\">Disable</option>");
	}
	else
	{
		printf("<option value=\"enabled\">Enable</option>");
		printf("<option selected value=\"disabled\">Disable</option>");
	}
	printf("</select>");
	printf("</td>");
	printf("</tr>");
	printf("<tr>");
	printf("<td>");
	printf("SSID");
	printf("</td>");
	printf("<td>");
	printf("<input id=\"wifi_ap\" required style=\"width:128px\" type=\"text\" name=\"wifi_ap\" maxlength='32' value=\"%s\">",conf->WiFi_SSID);
	printf("<input type=\"button\" style=\"width:75px; margin-left:3px\" id=\"btn_wifi_scan\" name=\"btn_wifi_scan\" value=\"Scan\" onclick=\"scan_wifi(0);\">");
	printf("<button type=\"button\" hidden=\"true\" id=\"btn_wifi_scanning\" style=\"margin-left: 132px;margin-top: -28px;width: 72px;border-radius: 5px;border: 0px;height: 26px;\" ><i class=\"fa fa-spinner fa-pulse fa-1x fa-fw\"></i></button>");
	printf("</td>");
	printf("</tr>");
	printf("<tr>");
	printf("<td>");
	printf("Security");
	printf("</td>");
	printf("<td>");
	printf("<select title=\"wifi_security\" id=\"wifi_security\" name=\"wifi_security\" onChange=\"changetextbox();\">");
	if(strcmp(conf->wifi_security,"wep") == 0)
	{
		printf("<option value=\"none\">None</option>");
		printf("<option selected value=\"wep\">WEP</option>");
		printf("<option value=\"psk\">WPA-PSK</option>");
		printf("<option value=\"psk2\">WPA2-PSK</option>");
	}
	else if(strcmp(conf->wifi_security,"psk") == 0)
	{
		printf("<option value=\"none\">None</option>");
		printf("<option value=\"wep\">WEP</option>");
		printf("<option selected value=\"psk\">WPA-PSK</option>");
		printf("<option value=\"psk2\">WPA2-PSK</option>");
	}
	else if(strcmp(conf->wifi_security,"psk2") == 0)
	{
		printf("<option value=\"none\">None</option>");
		printf("<option value=\"wep\">WEP</option>");
		printf("<option value=\"psk\">WPA-PSK</option>");
		printf("<option selected value=\"psk2\">WPA2-PSK</option>");
	}
	else
	{
		printf("<option selected value=\"none\">None</option>");
		printf("<option value=\"wep\">WEP</option>");
		printf("<option value=\"psk\">WPA-PSK</option>");
		printf("<option value=\"psk2\">WPA2-PSK</option>");
	}
	printf("</select>");
	printf("</td>");
	printf("</tr>");
	printf("<tr>");
	printf("<td>");
	printf("Password");
	printf("</td>");
	printf("<td>");
	printf("<input id=\"wifi_pwd\" required type=\"password\" name=\"wifi_pwd\" maxlength='32' value=\"%s\">",conf->wifi_pass);
	printf("</td>");
	printf("</tr>");
	printf("<tr>");
	printf("<td>");
	printf("Protocol");
	printf("</td>");
	printf("<td>");
	printf("<select title=\"mode_wifi\" id=\"mode_wifi\" name=\"mode_wifi\" onChange=\"changetextbox();\">");
	if(strcmp(conf->wifi_mode,"static") == 0)
	{
		printf("<option selected value=\"static\">Static</option>");
		printf("<option value=\"dhcp\">DHCP</option>");
	}
	else
	{
		printf("<option value=\"static\">Static</option>");
		printf("<option selected value=\"dhcp\">DHCP</option>");
	}
	printf("</select>");
	printf("</td>");
	printf("</tr>");
	printf("<tr>");
	printf("<td>");
	printf("IP");
	printf("</td>");
	printf("<td>");
	printf("<input id=\"ip_wifi\" required pattern=\"^[1-9]{1}[0-9]{1,2}\\.([0-9]{1,3}\\.){2}[0-9]{1,3}$\" maxlength='15' name=\"ip_wifi\" value=\"%s\">",conf->ip_wifi);
	printf("</td>");
	printf("</tr>");
	printf("<tr>");
	printf("<td>");
	printf("Gateway");
	printf("</td>");
	printf("<td>");
	printf("<input id=\"gateway_wifi\" required pattern=\"^[1-9]{1}[0-9]{1,2}\\.([0-9]{1,3}\\.){2}[0-9]{1,3}$\" maxlength='15' name=\"gateway_wifi\" value=\"%s\">",conf->gateway_wifi);
	printf("</td>");
	printf("</tr>");
	printf("<tr>");
	printf("<td>");
	printf("DNS");
	printf("</td>");
	printf("<td>");
	printf("<input id=\"dns_wifi\" required pattern=\"^[1-9]{1}[0-9]{1,2}\\.([0-9]{1,3}\\.){2}[0-9]{1,3}$\" maxlength='15' name=\"dns_wifi\" value=\"%s\">",conf->dns_wifi);
	printf("</td>");
	printf("</tr>");
	printf("<tr>");
	printf("<td>");
	printf("Netmask");
	printf("</td>");
	printf("<td>");
	printf("<input id=\"netmask_wifi\" required pattern=\"^[1-9]{1}[0-9]{1,2}\\.([0-9]{1,3}\\.){2}[0-9]{1,3}$\" maxlength='15' name=\"netmask_wifi\" value=\"%s\">",conf->netmask_wifi);
	printf("</td>");
	printf("</tr>");
	printf("</table>");
	printf("<br>");
	printf("&ensp;&ensp;&ensp;&ensp;&ensp;&ensp;&ensp;&ensp;&ensp;&ensp;&ensp;&ensp;&ensp;&ensp;&ensp;&ensp;&ensp;&ensp;&ensp;&ensp;&ensp;");
	printf("<input type=\"submit\" value=\"Save\" style=\"width: 80px\">");
	printf("</form>");
	printf("</form>");
	printf("<form action=\"config.cgi\" id=\"wifi_scan_form\" name=\"wifi_scan_form\" method=\"POST\">");
	printf("<input type=\"hidden\" id=\"wifi_scan\" name=\"wifi_scan\" value=\"true\">");
    printf("</form>");
	include_wifi_list_popup();
	printf("</div>");
	
	//GSM subtab
	printf("<div id=\"gsm\" class=\"subtabcontent\">");
	printf("<form action=\"config.cgi\" id=\"gsm_form\" name=\"gsm_form\" method=\"POST\" onsubmit=\"submitNeedsRebootWarning();\">");
	printf("<table style=\"width:450px\">");
	printf("<h3>GSM</h3>");
	printf("<p>Enable GSM and then configure Access Point Name to use the GSM service</p><BR>");
	printf("<tr>");
	printf("<td style=\"width:250px\">");
	printf("GSM Status");
	printf("</td>");
	printf("<td style=\"width:200px\">");
	printf("<select title=\"gsm_en\" id=\"gsm_en\" name=\"gsm_en\" onChange=changetextbox();>");
	if(strcmp(conf->gsm_stat,"enable") == 0)
	{
		printf("<option selected value=\"enable\">Enable</option>");
		printf("<option value=\"disable\">Disable</option>");
	}
	else
	{
		printf("<option value=\"enable\">Enable</option>");
		printf("<option selected value=\"disable\">Disable</option>");
	}
	printf("</select>");
	printf("</td>");
	printf("</tr>");
	printf("<tr>");
	printf("<td>");
	printf("APN");
	printf("</td>");
	printf("<td>");
	printf("<input id=\"gsm_apn\" type=\"search\" required value=\"%s\" list=\"apns\" name=\"gsm_apn\">", conf->gsm_apn);
	printf("<datalist id=\"apns\">");
    printf("<option value=\"www\">");
    printf("<option value=\"jionet\">");
	printf("<option value=\"airtelgprs.com\">");
    printf("<option value=\"bsnlnet\">");
    printf("</datalist>");
	printf("</td>");
	printf("</tr>");
	printf("</table>");
	printf("<BR>");
#if 0
	printf("<h3>SMS</h3>");
	printf("<p>SMS can be used only if GSM status is enabled. The user numbers should begin with country code eg: +910123456789</p><BR>");
	printf("<table style=\"width:450px\">");
#if ENABLE_SMS_SERVIVE_SENTER
	printf("<tr>");
	printf("<td style=\"width:250px\">");
	printf("Service Center No.");
	printf("</td>");
	printf("<td style=\"width:200px\">");
	printf("<input id=\"sms_service_center\" type=\"text\" name=\"sms_service_center\" value=\"%s\">", conf->sms_service_center);
	printf("</td>");
	printf("</tr>");
#endif
	printf("<tr>");
	printf("<td style=\"width:250px\">");
	printf("User1 No.");
	printf("</td>");
	printf("<td>");
	printf("<input id=\"sms_user1\" type=\"text\" name=\"sms_user1\" value=\"%s\">", conf->sms_user1);
	printf("</td>");
	printf("</tr>");
	printf("<tr>");
	printf("<td style=\"width:200px\">");
	printf("User2 No.");
	printf("</td>");
	printf("<td>");
	printf("<input id=\"sms_user2\" type=\"text\" name=\"sms_user2\" value=\"%s\">", conf->sms_user2);
	printf("</td>");
	printf("</tr>");
	printf("</table>");
	printf("<br>");
#endif
	printf("&ensp;&ensp;&ensp;&ensp;&ensp;&ensp;&ensp;&ensp;&ensp;&ensp;&ensp;&ensp;&ensp;&ensp;&ensp;&ensp;&ensp;&ensp;&ensp;&ensp;&ensp;");
	printf("<input type=\"submit\" value=\"Save\" style=\"width: 80px\">");
	printf("</form>");
	printf("</form>");
	printf("</div>");

	//NTP subtab
	printf("<div id=\"ntp\" class=\"subtabcontent\">");
	printf("<form action=\"config.cgi\" id=\"ntp_form\" name=\"ntp_form\" method=\"POST\" onsubmit=\"submitNeedsRebootWarning();\">");
	printf("<table style=\"width:450px\">");
	printf("<h3>NTP</h3>");
	printf("<tr>");
	printf("<td style=\"width:250px\">");
	printf("server address");
	printf("</td>");
	printf("<td>");
	printf("<input type=\"search\" list=\"ntp_servers\" id=\"ntp\" pattern=\"^[a-zA-Z0-9.]+$\" value=\"%s\" minlength='3' maxlength='24' name=\"ntp_server\" required>",conf->ntp_server);
	printf("<datalist id=\"ntp_servers\">");
    printf("<option value=\"0.pool.ntp.org\">");
    printf("<option value=\"0.lede.pool.ntp.org\">");
    printf("</datalist>");
	printf("</td>");
	printf("</tr>");
	printf("<tr>");
	printf("<td style=\"width:250px\">");
	printf("Timezone");
	printf("</td>");
	printf("<td>");
	printf("<input type=\"search\" list=\"timezones\" id=\"tz\"  value=\"%s\" name=\"tz\" required>", conf->timezone);
	include_tz_datalist();
	printf("</td>");
	printf("</tr>");
	printf("</table>");
	printf("<br>");
	printf("&ensp;&ensp;&ensp;&ensp;&ensp;&ensp;&ensp;&ensp;&ensp;&ensp;&ensp;&ensp;&ensp;&ensp;&ensp;&ensp;&ensp;&ensp;&ensp;&ensp;&ensp;");
	printf("<input type=\"submit\" value=\"Save\" style=\"width: 80px\">");
	printf("</form>");
	printf("</form>");
	printf("</div>");

	printf("</div>");
}

void open_settings_div(dev_conf_t *conf)
{
	//Settings Tab 
	printf("<div id=\"Settings\" class=\"tabcontent\">");
	printf("<div class=\"subtab\">");
	printf("<button class=\"subtablinks\" style=\"width: 25%%\" onclick=\"openSubTab(event, 'http')\">HTTP</button>");
	printf("<button class=\"subtablinks\" style=\"width: 25%%\" onclick=\"openSubTab(event, 'mqtt')\">MQTT</button>");
	printf("<button class=\"subtablinks\" style=\"width: 25%%\" onclick=\"openSubTab(event, 'device')\">Device Settings</button>");
	printf("</div>");

	//HTTP subtab
	printf("<div id=\"http\" class=\"subtabcontent\">");
	printf("<form action=\"config.cgi\" id=\"indexPage\" name=\"indexPage\" method=\"POST\" onsubmit=\"submitNeedsRebootWarning();\">");
	printf("<h4>HTTP</h4>");
	printf("<table style=\"width:450px\">");
	printf("<tr>");
	printf("<td style=\"width:250px\">");
	printf("Status");
	printf("</td>");
	printf("<td style=\"width:200px\">");
	printf("<select title=\"http_en\" id=\"http_en\" name=\"http_en\" onChange=changetextbox();>");
	if(strcmp(conf->http_status,"enable") == 0)
	{
		printf("<option selected value=\"enable\">Enable</option>");
		printf("<option value=\"disable\">Disable</option>");
	}
	else
	{
		printf("<option value=\"enable\">Enable</option>");
		printf("<option selected value=\"disable\">Disable</option>");
	}
	printf("</select>");
	printf("</td>");
	printf("</tr>");
	printf("<tr>");
	printf("<td>");
	printf("IP");
	printf("</td>");
	printf("<td>");
	printf("<input id=\"http_ip\" required name=\"http_ip\" pattern=\"^[1-9]{1}[0-9]{0,2}\\.([0-9]{1,3}\\.){2}[0-9]{1,3}$\" type=\"text\" name=\"http_ip\" value=\"%s\">", conf->http_server_IP);
	printf("</td>");
	printf("</tr>");
	printf("<tr>");
	printf("<td>");
	printf("Port");
	printf("</td>");
	printf("<td>");
	printf("<input id=\"http_port\" required  type=\"number\" max='65536' min='1' name=\"http_port\" value=\"%d\">", atoi(conf->http_server_Port));
	printf("</td>");
	printf("</tr>");
	printf("</table>");
	printf("<br>");
	printf("&ensp;&ensp;&ensp;&ensp;&ensp;&ensp;&ensp;&ensp;&ensp;&ensp;&ensp;&ensp;&ensp;&ensp;&ensp;&ensp;&ensp;&ensp;&ensp;&ensp;&ensp;");
	printf("<input type=\"submit\" value=\"Save\" style=\"width: 80px\">");
	printf("</form>");
	printf("</div>");

	//MQTT subtab
	printf("<div id=\"mqtt\" class=\"subtabcontent\">");
	printf("<form action=\"config.cgi\" id=\"indexPage\" name=\"indexPage\" method=\"POST\" onsubmit=\"submitNeedsRebootWarning();\">");
	printf("<h4>MQTT</h4>");
	printf("<table style=\"width:450px\">");
	printf("<tr>");
	printf("<td style=\"width:250px\">");
	printf("Status");
	printf("</td>");
	printf("<td style=\"width:200px\">");
	printf("<select title=\"mqtt_en\" id=\"mqtt_en\" name=\"mqtt_en\" onChange=changetextbox();>");
	if(strcmp(conf->mqtt_status,"enable") == 0)
	{
		printf("<option selected value=\"enable\">Enable</option>");
		printf("<option value=\"disable\">Disable</option>");
	}
	else
	{
		printf("<option value=\"enable\">Enable</option>");
		printf("<option selected value=\"disable\">Disable</option>");
	}
	printf("</select>");
	printf("</td>");
	printf("</tr>");
	printf("<tr>");
	printf("<td>");
	printf("Broker Hostname");
	printf("</td>");
	printf("<td>");
	printf("<input id=\"mqtt_url\"  required type=\"text\" name=\"mqtt_url\" value=\"%s\">", conf->mqtt_url);
	printf("</td>");
	printf("</tr>");
	printf("<tr>");
	printf("<td>");
	printf("Broker Port");
	printf("</td>");
	printf("<td>");
	printf("<input id=\"mqtt_port\" required type=\"number\" max='65536' min='1' name=\"mqtt_port\" value=\"%d\">", (atoi)(conf->mqtt_port));
	printf("</td>");
	printf("</tr>");
	printf("<tr>");
	printf("<td>");
	printf("Topic");
	printf("</td>");
	printf("<td>");
	printf("<input id=\"mqtt_topic\"  required type=\"text\" name=\"mqtt_topic\" value=\"%s\">", conf->mqtt_topic);
	printf("</td>");
	printf("</tr>");
	printf("<tr>");
	printf("<td>");
	printf("Client ID");
	printf("</td>");
	printf("<td>");
	printf("<input id=\"mqtt_id\"  required type=\"text\" name=\"mqtt_id\" value=\"%s\">", conf->mqtt_client_id);
	printf("</td>");
	printf("</tr>");
	printf("<tr>");
	printf("<td>");
	printf("Username");
	printf("</td>");
	printf("<td>");
	printf("<input id=\"mqtt_uname\"  type=\"text\" name=\"mqtt_uname\" value=\"%s\">", conf->mqtt_username);
	printf("</td>");
	printf("</tr>");
	printf("<tr>");
	printf("<td>");
	printf("Password");
	printf("</td>");
	printf("<td>");
	printf("<input id=\"mqtt_passwd\"  type=\"password\" name=\"mqtt_passwd\" value=\"%s\">", conf->mqtt_passwd);
	printf("</td>");
	printf("</tr>");
	printf("<tr>");
	printf("<td>");
	printf("QoS");
	printf("</td>");
	printf("<td style=\"width:200px\">");
	printf("<select title=\"QoS\" id=\"mqtt_qos\" name=\"mqtt_qos\">");
	if(strcmp(conf->mqtt_qos,"2") == 0)
	{
		printf("<option value=\"0\">0</option>");
		printf("<option value=\"1\">1</option>");
		printf("<option selected=\"selected\" value=\"2\">2</option>");
	}
	else if(strcmp(conf->mqtt_qos,"1") == 0)
	{
		printf("<option value=\"0\">0</option>");
		printf("<option selected=\"selected\" value=\"1\">1</option>");
		printf("<option value=\"2\">2</option>");
	}
	else
	{
		printf("<option selected=\"selected\" value=\"0\">0</option>");
		printf("<option value=\"1\">1</option>");
		printf("<option value=\"2\">2</option>");
	}
	printf("</select>");
	printf("</td>");
	printf("</tr>");
	printf("</table>");
	printf("<br>");
	printf("&ensp;&ensp;&ensp;&ensp;&ensp;&ensp;&ensp;&ensp;&ensp;&ensp;&ensp;&ensp;&ensp;&ensp;&ensp;&ensp;&ensp;&ensp;&ensp;&ensp;&ensp;");
	printf("<input type=\"submit\" value=\"Save\" style=\"width: 80px\">");
	printf("</form>");
	printf("</div>");

	//Device settings subtab
	printf("<div id=\"device\" class=\"subtabcontent\">");
	printf("<form action=\"config.cgi\" id=\"indexPage\" name=\"indexPage\" method=\"POST\" onsubmit=\"submitNeedsRebootWarning();\">");
	printf("<h4>Device Settings</h4>");
	printf("<table style=\"width:450px\">");
	printf("<tr>");
	printf("<td style=\"width:250px\">");
	printf("Sampling Interval (Sec)");
	printf("</td>");
	printf("<td style=\"width:200px\">");
	printf("<input id=\"interval\" type=\"number\" min=\"15\" max=\"1200\" value=\"%d\" name=\"interval\" required>",atoi(conf->interval));
	printf("</td>");
	printf("</tr>");
	printf("<tr>");
	printf("<td>");
	printf("Device ID");
	printf("</td>");
	printf("<td>");
	printf("<input id=\"deviceid\" pattern=\"^[a-zA-Z0-9.]+$\" value=\"%s\" name=\"deviceid\" minlength='3' maxlength='16' required>",conf->device_id);
	printf("</td>");
	printf("</tr>");
	printf("</table>");
	printf("<br>");
	printf("&ensp;&ensp;&ensp;&ensp;&ensp;&ensp;&ensp;&ensp;&ensp;&ensp;&ensp;&ensp;&ensp;&ensp;&ensp;&ensp;&ensp;&ensp;&ensp;&ensp;&ensp;");
	printf("<input type=\"submit\" value=\"Save\" style=\"width: 80px\">");
	printf("</form>");
	printf("</div>");

	printf("</div>");
}

void include_file_dwnld_html()
{
	printf("<div id=\"Download\" class=\"tabcontent\">");
	printf("<BR>File Download<BR><BR>");
	printf("<form action=\"download.cgi\" id=\"file_dwnld_form\" name=\"file_dwnld_form\" method=\"POST\">");
	printf("<input type=\"submit\" value=\"click here\">");
	printf("<form>");
	printf("</div>");
}

void include_wifi_list_popup()
{
	uint8_t wifi_ap_index = 0;

	printf("<div id=\"popup_wifi\" class=\"fullscreenContainer\">");
	printf("<div id=\"popup_wifi_ap\" class=\"formPopup\" style=\"border: 2px solid #ddd;\">");

	printf("<table style=\"margin-top:25px\">");
	printf("<h3 style=\"text-align:center\"> Available Wi-Fi networks </h3>");
	printf("<button type=\"button\" style=\"margin-left: 522px; margin-top: -36px;\" onclick=\"close_wifi_popup();\"><i class=\"fa fa-times\" aria-hidden=\"true\"></i></button>");
	printf("<button type=\"button\" id=\"btn2_wifi_scan\" style=\"margin-left: 490px; margin-top: -36px;\" onclick=\"scan_wifi(1);\"><i class=\"fa fa-spinner\" aria-hidden=\"true\"></i></button>");
	printf("<button type=\"button\" hidden=\"true\" id=\"btn2_wifi_scanning\" style=\"margin-left: 490px; margin-top: -36px;\"><i class=\"fa fa-spinner fa-pulse\" aria-hidden=\"true\"></i></button>");
	printf("<tr>");
	printf("<td style=\"font-size:14px; font-style:italic; font-weight:800\">SSID</td>");
	printf("<td style=\"font-size:14px; font-style:italic; font-weight:800\">Signal Strength</td>");
	printf("<td style=\"font-size:14px; font-style:italic; font-weight:800\">RSSI</td>");
	printf("<td style=\"font-size:14px; font-style:italic; font-weight:800\">Security</td>");
	printf("<td style=\"font-size:14px; font-style:italic; font-weight:800\">Action</td>");
	printf("</tr>");

	while(wifi_ap_index < 32)
	{
		if(NULL != wifi_ap_info[wifi_ap_index])
		{
			if(strlen(wifi_ap_info[wifi_ap_index]->ssid) > 0)
			{
				printf("<tr>");
				printf("<td style=\"height:23px; font-size:14px; font-stle=italic\">%s</td>",  wifi_ap_info[wifi_ap_index]->ssid);
				printf("<td style=\"height:23px; font-size:14px; font-stle=italic\">%s</td>",  wifi_ap_info[wifi_ap_index]->sig_strength);
				printf("<td style=\"height:23px; font-size:14px; font-stle=italic\">%s</td>", wifi_ap_info[wifi_ap_index]->rssi);
				printf("<td style=\"height:23px; font-size:14px; font-stle=italic\">%s</td>", wifi_ap_info[wifi_ap_index]->encryption);
				printf("<td><input type=\"button\" style=\"width:60px; height:23px\" value=\"select\" onclick=\"select_wifi(%d);\"></td>", wifi_ap_index);
				printf("</tr>");
				printf("<form action=\"config.cgi\" id=\"form_wifi_selected%d\" method=\"POST\">", wifi_ap_index);
				printf("<input type=\"hidden\" name=\"wifi_scan\" value=\"select\">");
				printf("<input type=\"hidden\" name=\"ssid\" value=\"%s\">", wifi_ap_info[wifi_ap_index]->ssid);
				printf("<input type=\"hidden\" name=\"signal\" value=\"%s\">", wifi_ap_info[wifi_ap_index]->sig_strength);
				printf("<input type=\"hidden\" name=\"rssi\" value=\"%s\">", wifi_ap_info[wifi_ap_index]->rssi);
				printf("<input type=\"hidden\" name=\"enc\" value=\"%s\">", wifi_ap_info[wifi_ap_index]->encryption);
				printf("</form>");
			}
		}
		wifi_ap_index++;
	}

	printf("</table>");
    printf("</form>");
	printf("</div>");
	printf("</div>");

}

void include_tz_datalist()
{
	printf("<datalist id=\"timezones\">");
    printf("<option value=\"(UTC-12) Internation Date Line West\">");
    printf("<option value=\"(UTC-11) Coordinated Universal Time - 11\">");
	printf("<option value=\"(UTC-10) Aleutian Islands\">");
    printf("<option value=\"(UTC-10) Hawaii\">");
    printf("<option value=\"(UTC-9:30) Marquesas Islands\">");
    printf("<option value=\"(UTC-9) Alaska\">");
    printf("<option value=\"(UTC-9) Coordinated Universal Time - 09\">");
    printf("<option value=\"(UTC-8) Baja California\">");
    printf("<option value=\"(UTC-8) Coordinated Universal Time - 08\">");
    printf("<option value=\"(UTC-8) Pacific Time (US & Canada)\">");
    printf("<option value=\"(UTC-7) Arizona\">");
    printf("<option value=\"(UTC-7) Chihuahua, La Paz, Mazatlan\">");
	printf("<option value=\"(UTC-7) Mountain Time (US & Canada)\">");
	printf("<option value=\"(UTC-7) Yukon\">");
	printf("<option value=\"(UTC-6) Central America\">");
	printf("<option value=\"(UTC-6) Central Time (US & Canada)\">");
	printf("<option value=\"(UTC-6) Easter Island\">");
	printf("<option value=\"(UTC-6) Guadalajara, Mexico City, Monterrey\">");
	printf("<option value=\"(UTC-6) Saskatchewan\">");
	printf("<option value=\"(UTC-5) Bogota, Lima, Quito, Rio Branco\">");
	printf("<option value=\"(UTC-5) Chetumal\">");
	printf("<option value=\"(UTC-5) Eastern Time (US & Canada)\">");
	printf("<option value=\"(UTC-5) Haiti\">");
	printf("<option value=\"(UTC-5) Havana\">");
	printf("<option value=\"(UTC-5) Indiana(East)\">");
	printf("<option value=\"(UTC-5) Turks and Caicos\">");
	printf("<option value=\"(UTC-4) Asuncion\">");
	printf("<option value=\"(UTC-4) Atlantic Time (Canada)\">");
	printf("<option value=\"(UTC-4) Caracas\">");
	printf("<option value=\"(UTC-4) Cuiaba\">");
	printf("<option value=\"(UTC-4) Georgetown, La Paz, Manaus, San Juan\">");
	printf("<option value=\"(UTC-4) Santiago\">");
	printf("<option value=\"(UTC-3:30) Newfoundland\">");
	printf("<option value=\"(UTC-3) Araguaina\">");
	printf("<option value=\"(UTC-3) Brasilia\">");
	printf("<option value=\"(UTC-3) Cayenne, Fortaleza\">");
	printf("<option value=\"(UTC-3) City of Buenos Aires\">");
	printf("<option value=\"(UTC-3) Greenland\">");
	printf("<option value=\"(UTC-3) Montevideo\">");
	printf("<option value=\"(UTC-3) Punta Arenas\">");
	printf("<option value=\"(UTC-3) Saint Pierre and Miquelon\">");
	printf("<option value=\"(UTC-3) Salvador\">");
	printf("<option value=\"(UTC-2) Coordinated Universal Time - 02\">");
	printf("<option value=\"(UTC-1) Azores\">");
	printf("<option value=\"(UTC-1) Cabo Verde Is.\">");
	printf("<option value=\"(UTC) Coordinated Universal Time\">");
	printf("<option value=\"(UTC+0) Dublin, Edinburgh, Lisbon, London\">");
	printf("<option value=\"(UTC+0) Monrovia, Reykjavik\">");
	printf("<option value=\"(UTC+0) Sao Tome\">");
	printf("<option value=\"(UTC+1) Casablanca\">");
	printf("<option value=\"(UTC+1) Amsterdam, Berlin, Bern, Rome, Stockholm, Vienna\">");
	printf("<option value=\"(UTC+1) Belgrade, Bratislava, Budapest, Ljubljana, Prague\">");
	printf("<option value=\"(UTC+1) Brussels, Copenhagen, Madrid, Paris\">");
	printf("<option value=\"(UTC+1) Sarajevo, Skopje, Warsaw, Zagreb\">");
	printf("<option value=\"(UTC+1) West Central Africa\">");
	printf("<option value=\"(UTC+2) Amman\">");
	printf("<option value=\"(UTC+2) Athens, Bucharest\">");
	printf("<option value=\"(UTC+2) Beirut\">");
	printf("<option value=\"(UTC+2) Cairo\">");
	printf("<option value=\"(UTC+2) Chisinau\">");
	printf("<option value=\"(UTC+2) Damascus\">");
	printf("<option value=\"(UTC+2) Gaza, Hebron\">");
	printf("<option value=\"(UTC+2) Harare, Pretoria\">");
	printf("<option value=\"(UTC+2) Helsinki, Kyiv, Riga, Sofia, Tallinn, Vilnius\">");
	printf("<option value=\"(UTC+2) Jerusalem\">");
	printf("<option value=\"(UTC+2) Juba\">");
	printf("<option value=\"(UTC+2) Kaliningrad\">");
	printf("<option value=\"(UTC+2) Khartoum\">");
	printf("<option value=\"(UTC+2) Tripoli\">");
	printf("<option value=\"(UTC+2) Windhoek\">");
	printf("<option value=\"(UTC+3) Baghdad\">");
	printf("<option value=\"(UTC+3) Istanbul\">");
	printf("<option value=\"(UTC+3) Kuwait, Riyadh\">");
	printf("<option value=\"(UTC+3) Minsk\">");
	printf("<option value=\"(UTC+3) Moscow, St Petersburg\">");
	printf("<option value=\"(UTC+3) Nairobi\">");
	printf("<option value=\"(UTC+3) Volgograd\">");
	printf("<option value=\"(UTC+3:30) Tehran\">");
	printf("<option value=\"(UTC+4) Abu Dhabi, Muscat\">");
	printf("<option value=\"(UTC+4) Astrakhan, Ulyanovsk\">");
	printf("<option value=\"(UTC+4) Baku\">");
	printf("<option value=\"(UTC+4) Izhevsk, Samara\">");
	printf("<option value=\"(UTC+4) Port Louis\">");
	printf("<option value=\"(UTC+4) Saratov\">");
	printf("<option value=\"(UTC+4) Tbilisi\">");
	printf("<option value=\"(UTC+4) Yerevan\">");
	printf("<option value=\"(UTC+4:30) Kabul\">");
	printf("<option value=\"(UTC+5) Ashgabat, Tashkent\">");
	printf("<option value=\"(UTC+5) Ekaterinburg\">");
	printf("<option value=\"(UTC+5) Islamabad, Karachi\">");
	printf("<option value=\"(UTC+5) Qyzylorda\">");
	printf("<option value=\"(UTC+5:30) Chennai, Kolkata, Mumbai, New Delhi\">");
	printf("<option value=\"(UTC+5:30) Sri Jayawardenepura\">");
	printf("<option value=\"(UTC+5:45) Kathmandu\">");
	printf("<option value=\"(UTC+6) Astana\">");
	printf("<option value=\"(UTC+6) Dhaka\">");
	printf("<option value=\"(UTC+6) Omsk\">");
	printf("<option value=\"(UTC+6:30) Yangon (Rangoon)\">");
	printf("<option value=\"(UTC+7) Bangkok, Hanoi, Jakarta\">");
	printf("<option value=\"(UTC+7) Barnaul, Gomo, Altaysk\">");
	printf("<option value=\"(UTC+7) Hovd\">");
	printf("<option value=\"(UTC+7) Krasnoyarsk\">");
	printf("<option value=\"(UTC+7) Novosibirsk\">");
	printf("<option value=\"(UTC+7) Tomsk\">");
	printf("<option value=\"(UTC+8) Beijing, Chongqing, Hong Kong, Urumqi\">");
	printf("<option value=\"(UTC+8) Irkutsk\">");
	printf("<option value=\"(UTC+8) Kuala Lumpur, Singapore\">");
	printf("<option value=\"(UTC+8) Perth\">");
	printf("<option value=\"(UTC+8) Taipei\">");
	printf("<option value=\"(UTC+8) Ulaanbaatar\">");
	printf("<option value=\"(UTC+8:45) Eucla\">");
	printf("<option value=\"(UTC+9) Chita\">");
	printf("<option value=\"(UTC+9) Osaka, Sapporo, Tokyo\">");
	printf("<option value=\"(UTC+9) Pyongyang\">");
	printf("<option value=\"(UTC+9) Seoul\">");
	printf("<option value=\"(UTC+9) Yakutsk\">");
	printf("<option value=\"(UTC+9:30) Adelaide\">");
	printf("<option value=\"(UTC+9:30) Darwin\">");
	printf("<option value=\"(UTC+10) Brisbane\">");
	printf("<option value=\"(UTC+10) Canberra, Melbourne, Sydney\">");
	printf("<option value=\"(UTC+10) Guam, Port, Moresby\">");
	printf("<option value=\"(UTC+10) Hobart\">");
	printf("<option value=\"(UTC+10) Vladivostok\">");
	printf("<option value=\"(UTC+10:30) Lord Howe Island\">");
	printf("<option value=\"(UTC+11) Bougainville Island\">");
	printf("<option value=\"(UTC+11) Chokurdakh\">");
	printf("<option value=\"(UTC+11) Magadan\">");
	printf("<option value=\"(UTC+11) Norfolk Island\">");
	printf("<option value=\"(UTC+11) Sakhalin\">");
	printf("<option value=\"(UTC+11) Solomon Is., New Caledonia\">");
	printf("<option value=\"(UTC+12) Anadyr, Petropavlovsk-Kamchatsky\">");
	printf("<option value=\"(UTC+12) Auckland, Wellington\">");
	printf("<option value=\"(UTC+12) Coordinated Universal Time + 12\">");
	printf("<option value=\"(UTC+12) Fiji\">");
	printf("<option value=\"(UTC+12:45) Chatham Islands\">");
	printf("<option value=\"(UTC+13) coordinated Universal Time + 13\">");
	printf("<option value=\"(UTC+13) Nuku'alofa\">");
	printf("<option value=\"(UTC+13) Samoa\">");
	printf("<option value=\"(UTC+14) Kiritimati Island\">");
    printf("</datalist>");
}

void restore_lan_configuration(dev_conf_t *config)
{
	FILE *fp = NULL;
	char *line = NULL;
	char *token = NULL;
	char *start = NULL;
	size_t len = 0;

	fp = fopen(LAN_LOCAL_CONF_FILE, "r");
	if(NULL == fp)
	{
		return;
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
					strcpy(config->eth_mode,&start[1]);
				}
			}
			else if(strstr(token,"ip_eth") != NULL)
			{
				if((start = strstr(token,":")) != NULL)
				{
					strcpy(config->ip_eth,&start[1]);
				}
			}
			else if(strstr(token,"netmask_eth") != NULL)
			{
				if((start = strstr(token,":")) != NULL)
				{
					strcpy(config->netmask_eth,&start[1]);
				}
			}
			else if(strstr(token,"gateway_eth") != NULL)
			{
				if((start = strstr(token,":")) != NULL)
				{
					strcpy(config->gateway_eth,&start[1]);
				}
			}
			else if(strstr(token,"dns_eth") != NULL)
			{
				if((start = strstr(token,":")) != NULL)
				{
					strcpy(config->dns_eth,&start[1]);
				}
			}

			token = strtok(NULL,"\n");
		}
	}
}

void restore_wlan_configuration(dev_conf_t *config)
{
	FILE *fp = NULL;
	char *line = NULL;
	char *token = NULL;
	char *start = NULL;
	size_t len = 0;

	fp = fopen(WLAN_LOCAL_CONF_FILE, "r");
	if(NULL == fp)
	{
		return;
	}

	while(getline(&line,&len,fp) != EOF)
	{
		token = strtok(line, "\n");
		while(NULL != token)
		{
			if(strstr(token,"ip_wifi") != NULL)
			{
				if((start = strstr(token,":")) != NULL)
				{
					strcpy(config->ip_wifi,&start[1]);
				}
			}
			else if(strstr(token,"netmask_wifi") != NULL)
			{
				if((start = strstr(token,":")) != NULL)
				{
					strcpy(config->netmask_wifi,&start[1]);
				}
			}
			else if(strstr(token,"gateway_wifi") != NULL)
			{
				if((start = strstr(token,":")) != NULL)
				{
					strcpy(config->gateway_wifi,&start[1]);
				}
			}
			else if(strstr(token,"dns_wifi") != NULL)
			{
				if((start = strstr(token,":")) != NULL)
				{
					strcpy(config->dns_wifi,&start[1]);
				}
			}
			else if(strstr(token,"wifi_en") != NULL)
			{
				if((start = strstr(token,":")) != NULL)
				{
					strcpy(config->wifi_stat,&start[1]);
				}
			}
			else if(strstr(token,"mode_wifi") != NULL)
			{
				if((start = strstr(token,":")) != NULL)
				{
					strcpy(config->wifi_mode,&start[1]);
				}
			}
			else if(strstr(token,"wifi_ap") != NULL)
			{
				if((start = strstr(token,":")) != NULL)
				{
					if(NULL != &start[1])
					{
						strcpy(config->WiFi_SSID,&start[1]);
					}
				}
			}
			else if(strstr(token,"wifi_pwd") != NULL)
			{
				if((start = strstr(token,":")) != NULL)
				{
					if(NULL != &start[1])
					{
						strcpy(config->wifi_pass,&start[1]);
					}
				}
			}
			else if(strstr(token,"wifi_security") != NULL)
			{
				if((start = strstr(token,":")) != NULL)
				{
					if(NULL != &start[1])
					{
						strcpy(config->wifi_security,&start[1]);
					}
				}
			}

			token = strtok(NULL,"\n");
		}
	}
}

void restore_gsm_configuration(dev_conf_t *config)
{
	FILE *fp = NULL;
	char *line = NULL;
	char *token = NULL;
	char *start = NULL;
	size_t len = 0;

	fp = fopen(GSM_LOCAL_CONF_FILE, "r");
	if(NULL == fp)
	{
		return;
	}

	while(getline(&line,&len,fp) != EOF)
	{
		token = strtok(line, "\n");
		while(NULL != token)
		{
			if(strstr(token,"gsm_en") != NULL)
			{
				if((start = strstr(token,":")) != NULL)
				{
					if(NULL != &start[1])
					{
						strcpy(config->gsm_stat,&start[1]);
					}
				}
			}
			else if(strstr(token,"gsm_apn") != NULL)
			{
				if((start = strstr(token,":")) != NULL)
				{
					if(NULL != &start[1])
					{
						strcpy(config->gsm_apn,&start[1]);
					}
				}
			}
			else if(strstr(token,"sms_service_center") != NULL)
			{
				if((start = strstr(token,":")) != NULL)
				{
					if(NULL != &start[1])
					{
						strcpy(config->sms_service_center,&start[1]);
					}
				}
			}
			else if(strstr(token,"sms_user1") != NULL)
			{
				if((start = strstr(token,":")) != NULL)
				{
					if(NULL != &start[1])
					{
						strcpy(config->sms_user1,&start[1]);
					}
				}
			}
			else if(strstr(token,"sms_user2") != NULL)
			{
				if((start = strstr(token,":")) != NULL)
				{
					if(NULL != &start[1])
					{
						strcpy(config->sms_user2,&start[1]);
					}
				}
			}
			token = strtok(NULL,"\n");
		}
	}
}

void restore_ntp_configuration(dev_conf_t *config)
{
	FILE *fp = NULL;
	char *line = NULL;
	char *token = NULL;
	char *start = NULL;
	size_t len = 0;

	fp = fopen(NTP_LOCAL_CONF_FILE,"r");
	if(NULL == fp)
	{
		return;
	}

	while(getline(&line,&len,fp) != EOF)
	{
		token = strtok(line, "\n");
		while(NULL != token)
		{
			if(strstr(token,"ntp_server") != NULL)
			{
				if((start = strstr(token,":")) != NULL)
				{
					if(NULL != &start[1])
					{
						strcpy(config->ntp_server,&start[1]);
					}
				}
			}
			else if(strstr(token,"tz") != NULL)
			{
				if((start = strstr(token,":")) != NULL)
				{
					if(NULL != &start[1])
					{
						strcpy(config->timezone,&start[1]);
					}
				}
			}

			token = strtok(NULL,"\n");
		}
	}
}

void restore_http_configuration(dev_conf_t *config)
{
	FILE *fp = NULL;
	char *line = NULL;
	char *token = NULL;
	char *start = NULL;
	size_t len = 0;

	fp = fopen(HTTP_LOCAL_CONF_FILE,"r");
	if(NULL == fp)
	{
		return;
	}

	while(getline(&line,&len,fp) != EOF)
	{
		token = strtok(line, "\n");
		while(NULL != token)
		{
			if(strstr(token,"http_en") != NULL)
			{
				if((start = strstr(token,":")) != NULL)
				{
					strcpy(config->http_status,&start[1]);
				}
			}
			else if(strstr(token,"http_ip") != NULL)
			{
				if((start = strstr(token,":")) != NULL)
				{
					strcpy(config->http_server_IP,&start[1]);
				}
			}
			else if(strstr(token,"http_port") != NULL)
			{
				if((start = strstr(token,":")) != NULL)
				{
					strcpy(config->http_server_Port,&start[1]);
				}
			}

			token = strtok(NULL,"\n");
		}
	}
}

void restore_mqtt_configuration(dev_conf_t *config)
{
	FILE *fp = NULL;
	char *line = NULL;
	char *token = NULL;
	char *start = NULL;
	size_t len = 0;

	fp = fopen(MQTT_LOCAL_CONF_FILE,"r");
	if(NULL == fp)
	{
		return;
	}

	while(getline(&line,&len,fp) != EOF)
	{
		token = strtok(line, "\n");
		while(NULL != token)
		{
			if(strstr(token,"mqtt_en") != NULL)
			{
				if((start = strstr(token,":")) != NULL)
				{
					strcpy(config->mqtt_status,&start[1]);
				}
			}
			else if(strstr(token,"mqtt_url") != NULL)
			{
				if((start = strstr(token,":")) != NULL)
				{
					strcpy(config->mqtt_url,&start[1]);
				}
			}
			else if(strstr(token,"mqtt_port") != NULL)
			{
				if((start = strstr(token,":")) != NULL)
				{
					strcpy(config->mqtt_port,&start[1]);
				}
			}
			else if(strstr(token,"mqtt_id") != NULL)
			{
				if((start = strstr(token,":")) != NULL)
				{
					strcpy(config->mqtt_client_id,&start[1]);
				}
			}
			else if(strstr(token,"mqtt_topic") != NULL)
			{
				if((start = strstr(token,":")) != NULL)
				{
					strcpy(config->mqtt_topic,&start[1]);
				}
			}
			else if(strstr(token,"mqtt_qos") != NULL)
			{
				if((start = strstr(token,":")) != NULL)
				{
					strcpy(config->mqtt_qos,&start[1]);
				}
			}
			else if(strstr(token,"mqtt_uname") != NULL)
			{
				if((start = strstr(token,":")) != NULL)
				{
					strcpy(config->mqtt_username,&start[1]);
				}
			}
			else if(strstr(token,"mqtt_passwd") != NULL)
			{
				if((start = strstr(token,":")) != NULL)
				{
					strcpy(config->mqtt_passwd,&start[1]);
				}
			}
			token = strtok(NULL,"\n");
		}
	}
}

void restore_device_configuration(dev_conf_t *config)
{
	FILE *fp = NULL;
	char *line = NULL;
	char *token = NULL;
	char *start = NULL;
	size_t len = 0;

	fp = fopen(DEVICE_LOCAL_CONF_FILE,"r");
	if(NULL == fp)
	{
		return;
	}

	while(getline(&line,&len,fp) != EOF)
	{
		token = strtok(line, "\n");
		while(NULL != token)
		{
			if(strstr(token,"interval") != NULL)
			{
				if((start = strstr(token,":")) != NULL)
				{
					strcpy(config->interval,&start[1]);
				}
			}
			else if(strstr(token,"deviceid") != NULL)
			{
				if((start = strstr(token,":")) != NULL)
				{
					if(NULL != &start[1])
					{
						strcpy(config->device_id,&start[1]);
					}
				}
			}
			token = strtok(NULL,"\n");
		}
	}
}

void restore_configuration(dev_conf_t *config)
{
	restore_lan_configuration(config);
	restore_wlan_configuration(config);
	restore_gsm_configuration(config);
	restore_ntp_configuration(config);
	restore_http_configuration(config);
	restore_mqtt_configuration(config);
	restore_device_configuration(config);
	return;
}

void scan_wifi()
{
	FILE *fp = NULL;
	char json_string[8192] = { 0 };
	cJSON *root = NULL;
	uint8_t i = 0;

	system("ubus call onion wifi-scan '{\"device\":\"apcli0\"}' > /tmp/wifi_list.json");
	fp = fopen(WIFI_SCANNED_LIST, "r");
	if(NULL != fp)
	{
		size_t newLen = fread(json_string, sizeof(char), 8192, fp);
		json_string[newLen++] = '\0';
	    fclose(fp);

		root = cJSON_Parse(json_string);
		if(NULL != root)
		{
			cJSON *result_array = cJSON_GetObjectItem(root, "results");
			uint8_t array_size = cJSON_GetArraySize(result_array);
			i = 0;
			while(array_size--)
			{
				wifi_ap_info[i] = (wifi_ap_info_t *) calloc(1, sizeof(wifi_ap_info_t));
				if(NULL != wifi_ap_info[i])
				{
					cJSON *array_element = cJSON_GetArrayItem(result_array, i);
					cJSON *ssid = cJSON_GetObjectItem(array_element, "ssid");
					cJSON *sig_str = cJSON_GetObjectItem(array_element, "signalStrength");
					cJSON *rssi = cJSON_GetObjectItem(array_element, "rssi");
					cJSON *enc = cJSON_GetObjectItem(array_element, "encryption");
					const char *enc_str = (enc != NULL && cJSON_IsString(enc)) ? enc->valuestring : NULL;

					strncpy(wifi_ap_info[i]->ssid, ssid->valuestring, sizeof(wifi_ap_info[i]->ssid));
					strncpy(wifi_ap_info[i]->sig_strength, sig_str->valuestring, sizeof(wifi_ap_info[i]->sig_strength));
					strncpy(wifi_ap_info[i]->rssi, rssi->valuestring, sizeof(wifi_ap_info[i]->rssi));
					normalise_wifi_encryption(enc_str, wifi_ap_info[i]->encryption, sizeof(wifi_ap_info[i]->encryption));
				}

				i++;
			}

			cJSON_Delete(root);
		} 

	}

	return;
}

form_action_type_t get_page_invokation_type(char *data)
{
	form_action_type_t type = FORM_ACTION_UNKNOWN;

	if(NULL != strstr(data,"success=validauth"))
	{
		type = FORM_ACTION_LOGIN;
	}
	else if(NULL != strstr(data,"action=add"))
	{
		type = FORM_ACTION_MODBUS_DEV_NEW;
	}
	else if(NULL != strstr(data,"action=view"))
	{
		type = FORM_ACTION_MODBUS_DEV_VIEW;
	}
	else if(NULL != strstr(data,"action=edit"))
	{
		type = FORM_ACTION_MODBUS_DEV_EDIT;
	}
	else if(NULL != strstr(data,"action=delete"))
	{
		type = FORM_ACTION_MODBUS_DEV_DELETE;
	}
	else if(NULL != strstr(data,"action=refresh"))
	{
		type = FORM_ACTION_MODBUS_DEV_REFRESH;
	}
	else if(NULL != strstr(data,"action=swap"))
	{
		type = FORM_ACTION_MODBUS_DEV_SWAP_STATUS;
	}
	else if(NULL != strstr(data,"device_id="))
	{
		type = FORM_ACTION_MODBUS_DEV_UPDATE;
	}
	else if(NULL != strstr(data,"mbrw_slave_id="))
	{
		type = FORM_ACTION_MODBUS_RW_RESP;
	}
	else if(NULL != strstr(data,"mb_user_config="))
	{
		type = FORM_ACTION_MODBUS_USER_CONFIG;
	}
	else if(NULL != strstr(data, "mode_eth="))
	{
		type = FORM_ACTION_LAN_UPDATE;
	}
	else if(NULL != strstr(data, "wifi_en="))
	{
		type = FORM_ACTION_WLAN_UPDATE;	
	}
	else if(NULL != strstr(data, "gsm_en="))
	{
		type = FORM_ACTION_GSM_UPDATE;		
	}
	else if(NULL != strstr(data, "ntp_server="))
	{
		type = FORM_ACTION_NTP_UPDATE;		
	}
	else if(NULL != strstr(data, "http_en="))
	{
		type = FORM_ACTION_HTTP_UPDATE;		
	}
	else if(NULL != strstr(data, "mqtt_en="))
	{
		type = FORM_ACTION_MQTT_UPDATE;		
	}
	else if(NULL != strstr(data, "interval="))
	{
		type = FORM_ACTION_DEV_SETTINGS_UPDATE;		
	}
	else if(NULL != strstr(data, "wifi_scan=true"))
	{
		type = FORM_ACTION_WIFI_SCAN_OPEN;		
	}
	else if(NULL != strstr(data, "wifi_scan=close"))
	{
		type = FORM_ACTION_WIFI_SCAN_CLOSE;		
	}
	else if(NULL != strstr(data, "wifi_scan=select"))
	{
		type = FORM_ACTION_WIFI_SCAN_SELECT;		
	}
	else if(NULL != strstr(data, "analog_ch0_en="))
	{
		type = FORM_ACTION_ANALOG_UPDATE_0_10_V;		
	}
	else if(NULL != strstr(data, "analog_ch2_en="))
	{
		type = FORM_ACTION_ANALOG_UPDATE_4_20_mA;		
	}
	else if(NULL != strstr(data, "relay_en="))
	{
		type = FORM_ACTION_PERIPHERAL_UPDATE_RELAY;		
	}
	else if(NULL != strstr(data, "usb_en="))
	{
		type = FORM_ACTION_PERIPHERAL_UPDATE_USB;		
	}
	else if(NULL != strstr(data, "digital_ch0_en="))
	{
		type = FORM_ACTION_PERIPHERAL_UPDATE_DIGITAL;		
	}
	else if(NULL != strstr(data, "rs232_baudrate="))
	{
		type = FORM_ACTION_PERIPHERAL_UPDATE_RS232;		
	}
	else if(NULL != strstr(data, "reboot_flag=true"))
	{
		type = FORM_ACTION_REBOOT;		
	}
	else if(NULL != strstr(data, "mb_user_config_dev1="))
	{
		type = FORM_ACTION_MODBUS_USER_CONFIG;		
	}
	else
	{
		type = FORM_ACTION_UNKNOWN;
	}

	return type;
}