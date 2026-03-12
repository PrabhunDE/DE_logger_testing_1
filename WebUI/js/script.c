/*
 * script.c
 *
 *  Created on: 21-Jun-2021
 *      Author: anoop
 */

#include <stdio.h>
#include <string.h>
#include <stdbool.h>
#include <stdlib.h>
#include "../utils/utils.h"

bool mb_rw_enabled();

void parse_ssid_and_security(char *data, char *ssid, char *security)
{
	char *token = NULL;
	char *start = NULL;

	token = strtok(data, ",");
	while(NULL != token)
	{
		if(strstr(token,"ssid") != NULL)
		{
			if((start = strstr(token,"=")) != NULL)
			{
				strcpy(ssid, &start[1]);
			}
		}
		else if(strstr(token,"enc") != NULL)
		{
			if((start = strstr(token,"=")) != NULL)
			{
				strcpy(security, &start[1]);
			}
		}

		token = strtok(NULL, ",");
	}

}

void add_fontawesome_style()
{
   FILE *fp;
   char ch;

   fp = fopen("/www/cgi-bin/fa.js", "r"); // read mode

   if (fp == NULL)
   {
	  return;
   }

   while((ch = fgetc(fp)) != EOF)
	  printf("%c", ch);

   fclose(fp);
}

void change_page_based_on_form_data(char *data, form_action_type_t action_type)
{
	switch (action_type)
	{
	case FORM_ACTION_UNKNOWN:
	{
		//Nothing to do
		break;
	}
	case FORM_ACTION_LOGIN:
	{
		printf("document.getElementsByClassName('tablinks')[0].click();");
		printf("document.getElementsByClassName('tablinks')[0].click();");
		break;
	}
	case FORM_ACTION_MODBUS_DEV_NEW:
	{
		printf("document.getElementById(\"popup_fullscreen\").style.display = \"block\";");
		printf("document.getElementsByClassName('tablinks')[1].click();");
		printf("document.getElementById(\"formDevAdd\").style.display = \"block\";");
		printf("addRowInDevAdd();");
		break;
	}
	case FORM_ACTION_MODBUS_DEV_VIEW:
	{
		printf("document.getElementById(\"popup_fullscreen\").style.display = \"block\";");
		printf("document.getElementsByClassName('tablinks')[1].click();");
		printf("document.getElementById(\"formDevAdd\").style.display = \"block\";");
		break;
	}
	case FORM_ACTION_MODBUS_DEV_EDIT:
	{
		printf("document.getElementById(\"popup_fullscreen\").style.display = \"block\";");
		printf("document.getElementsByClassName('tablinks')[1].click();");
		printf("document.getElementById(\"formDevAdd\").style.display = \"block\";");
		break;
	}
	case FORM_ACTION_MODBUS_DEV_UPDATE:
	{
		printf("document.getElementsByClassName('tablinks')[1].click();");
		printf("document.getElementsByClassName('subtablinks')[4].click();");
		break;
	}
	case FORM_ACTION_MODBUS_DEV_DELETE:
	{
		printf("document.getElementsByClassName('tablinks')[1].click();");
		printf("document.getElementsByClassName('subtablinks')[4].click();");
		break;
	}
	case FORM_ACTION_MODBUS_DEV_SWAP_STATUS:
	{
		printf("document.getElementsByClassName('tablinks')[1].click();");
		printf("document.getElementsByClassName('subtablinks')[4].click();");
		break;
	}
	case FORM_ACTION_MODBUS_DEV_REFRESH:
	{
		printf("document.getElementsByClassName('tablinks')[1].click();");
		printf("document.getElementsByClassName('subtablinks')[4].click();");
		break;
	}
	case FORM_ACTION_MODBUS_RW_RESP:
	{
		printf("document.getElementsByClassName('tablinks')[1].click();");
		printf("document.getElementsByClassName('subtablinks')[5].click();");
		printf("document.getElementById(\"popup_fullscreen\").style.display = \"block\";");
		printf("document.getElementById(\"popupMbResp\").style.display = \"block\";");
		break;
	}
	case FORM_ACTION_MODBUS_USER_CONFIG:
	{
		printf("document.getElementsByClassName('tablinks')[1].click();");
		printf("document.getElementsByClassName('subtablinks')[6].click();");
		break;
	}
	case FORM_ACTION_LAN_UPDATE:
	{
		printf("document.getElementsByClassName('tablinks')[0].click();");
		printf("document.getElementsByClassName('subtablinks')[0].click();");
		break;
	}
	case FORM_ACTION_WLAN_UPDATE:
	{
		printf("document.getElementsByClassName('tablinks')[0].click();");
		printf("document.getElementsByClassName('subtablinks')[1].click();");
		break;
	}
	case FORM_ACTION_GSM_UPDATE:
	{
		printf("document.getElementsByClassName('tablinks')[0].click();");
		printf("document.getElementsByClassName('subtablinks')[2].click();");
		break;
	}
	case FORM_ACTION_NTP_UPDATE:
	{
		printf("document.getElementsByClassName('tablinks')[0].click();");
		printf("document.getElementsByClassName('subtablinks')[3].click();");
		break;
	}
	case FORM_ACTION_HTTP_UPDATE:
	{
		printf("document.getElementsByClassName('tablinks')[4].click();");
		printf("document.getElementsByClassName('subtablinks')[12].click();");
		break;
	}
	case FORM_ACTION_MQTT_UPDATE:
	{
		printf("document.getElementsByClassName('tablinks')[4].click();");
		printf("document.getElementsByClassName('subtablinks')[13].click();");
		break;
	}
	case FORM_ACTION_DEV_SETTINGS_UPDATE:
	{
		printf("document.getElementsByClassName('tablinks')[4].click();");
		printf("document.getElementsByClassName('subtablinks')[14].click();");
		break;
	}
	case FORM_ACTION_WIFI_SCAN_OPEN:
	{
		printf("document.getElementById(\"popup_wifi\").style.display = \"block\";");
		printf("document.getElementsByClassName('tablinks')[0].click();");
		printf("document.getElementsByClassName('subtablinks')[1].click();");
		printf("document.getElementById(\"popup_wifi_ap\").style.display = \"block\";");
		break;
	}
	case FORM_ACTION_WIFI_SCAN_CLOSE:
	{
		printf("document.getElementsByClassName('tablinks')[0].click();");
		printf("document.getElementsByClassName('subtablinks')[1].click();");
		break;
	}
	case FORM_ACTION_WIFI_SCAN_SELECT:
	{
		char ssid[64] = { 0 };
		char security[16] = { 0 };
		parse_ssid_and_security(data, ssid, security);
		security[strlen(security) - 1] = '\0'; //remove newline character at the end
		printf("document.getElementById(\"wifi_en\").selectedIndex=\"0\";");
		printf("document.getElementById(\"wifi_ap\").value=\"%s\";", ssid);
		if(0 == strcmp(security, "none"))
			printf("document.getElementById(\"wifi_security\").selectedIndex=\"0\";");
		else if(0 == strcmp(security, "wep"))
			printf("document.getElementById(\"wifi_security\").selectedIndex=\"1\";");
		else if(0 == strcmp(security, "psk"))
			printf("document.getElementById(\"wifi_security\").selectedIndex=\"2\";");
		else if(0 == strcmp(security, "psk2"))
			printf("document.getElementById(\"wifi_security\").selectedIndex=\"3\";");
		else
			printf("document.getElementById(\"wifi_security\").selectedIndex=\"3\";");
		printf("document.getElementById(\"wifi_pwd\").value='';");
		printf("document.getElementsByClassName('tablinks')[0].click();");
		printf("document.getElementsByClassName('subtablinks')[1].click();");
		break;
	}
	case FORM_ACTION_ANALOG_UPDATE_0_10_V:
	{
		printf("document.getElementsByClassName('tablinks')[2].click();");
		printf("document.getElementsByClassName('subtablinks')[7].click();");
		break;
	}
	case FORM_ACTION_ANALOG_UPDATE_4_20_mA:
	{
		printf("document.getElementsByClassName('tablinks')[2].click();");
		printf("document.getElementsByClassName('subtablinks')[8].click();");
		break;
	}
	case FORM_ACTION_PERIPHERAL_UPDATE_RELAY:
	{
		printf("document.getElementsByClassName('tablinks')[3].click();");
		printf("document.getElementsByClassName('subtablinks')[9].click();");
		break;
	}
	case FORM_ACTION_PERIPHERAL_UPDATE_RS232:
	{
		printf("document.getElementsByClassName('tablinks')[3].click();");
		printf("document.getElementsByClassName('subtablinks')[9].click();");
		break;
	}
	case FORM_ACTION_PERIPHERAL_UPDATE_USB:
	{
		printf("document.getElementsByClassName('tablinks')[3].click();");
		printf("document.getElementsByClassName('subtablinks')[10].click();");
		break;
	}	
	case FORM_ACTION_PERIPHERAL_UPDATE_DIGITAL:
	{
		printf("document.getElementsByClassName('tablinks')[3].click();");
		printf("document.getElementsByClassName('subtablinks')[11].click();");
		break;
	}	
	default:
	{
		printf("document.getElementsByClassName('tablinks')[0].click();");
		printf("document.getElementsByClassName('subtablinks')[0].click();");
		break;
	}
	}
}

void include_config_page_js(char *data, form_action_type_t action_type)
{
	//printf("<script src='https://kit.fontawesome.com/a076d05399.js' crossorigin='anonymous'></script>");
	//printf("<script src='https://cdnjs.cloudflare.com/ajax/libs/font-awesome/5.15.4/js/all.min.js'></script>");
	printf("<script>");
	add_fontawesome_style();
	printf("</script>");

	printf("<script>");
	printf("function display_ct() {");
	printf("var x = new Date();");
	printf("var month=x.getMonth()+1;");
	printf("var day=x.getDate();");
	printf("var year=x.getFullYear();");
	printf("if (month <10 ){month='0' + month;}");
	printf("if (day <10 ){day='0' + day;}");
	printf("var x3= month+'-'+day+'-'+year;");

	printf("var hour=x.getHours();");
	printf("var minute=x.getMinutes();");
	printf("var second=x.getSeconds();");
	printf("if(hour <10 ){hour='0'+hour;}");
	printf("if(minute <10 ) {minute='0' + minute; }");
	printf("if(second<10){second='0' + second;}");
	printf("var x3 = x3 + ' ' +  hour+':'+minute+':'+second;");

	printf("document.getElementById(\"datetimes\").innerHTML = x3;");
	printf("var refresh=1000;"); // Refresh rate in milli seconds
	printf("mytime=setTimeout(\"display_ct()\",refresh);}");

	printf("function initPage(){");
	printf("display_ct();");

	change_page_based_on_form_data(data, action_type);

	printf("changetextbox();}");

	printf("function openTab(evt, tabName, subTabIndex) {");
	printf("var i, tabcontent, tablinks, subtabcontent;");
	printf("tabcontent = document.getElementsByClassName(\"tabcontent\");");
	printf("for (i = 0; i < tabcontent.length; i++) {");
	printf("tabcontent[i].style.display = \"none\";");
	printf("}");
	printf("tablinks = document.getElementsByClassName(\"tablinks\");");
	printf("for (i = 0; i < tablinks.length; i++) {");
	printf("tablinks[i].className = tablinks[i].className.replace(\" active\", \"\");");
	printf("}");
	printf("subtabcontent = document.getElementsByClassName(\"subtabcontent\");");
	printf("for (i = 0; i < subtabcontent.length; i++) {");
	printf("subtabcontent[i].style.display = \"none\";");
	printf("}");
	printf("document.getElementById(tabName).style.display = \"block\";");
	printf("evt.currentTarget.className += \" active\";");
	printf("document.getElementsByClassName('subtablinks')[subTabIndex].click();");
	printf("}");

	printf("function openSubTab(evt, tabName) {");
	printf("var i, subtabcontent, subtablinks;");
	printf("subtabcontent = document.getElementsByClassName(\"subtabcontent\");");
	printf("for (i = 0; i < subtabcontent.length; i++) {");
	printf("subtabcontent[i].style.display = \"none\";");
	printf("}");
	printf("subtablinks = document.getElementsByClassName(\"subtablinks\");");
	printf("for (i = 0; i < subtablinks.length; i++) {");
	printf("subtablinks[i].className = subtablinks[i].className.replace(\" active\", \"\");");
	printf("}");
	printf("document.getElementById(tabName).style.display = \"block\";");
	printf("evt.currentTarget.className += \" active\";");
	printf("}");

	printf("function scan_wifi(type){");
	printf("if(type == 0){");
	printf("document.getElementById(\"btn_wifi_scan\").hidden=\"true\";");
	printf("document.getElementById(\"btn_wifi_scanning\").hidden=\"\";}");
	printf("else{");
	printf("document.getElementById(\"btn2_wifi_scan\").hidden=\"true\";");
	printf("document.getElementById(\"btn2_wifi_scanning\").hidden=\"\";}");
	printf("document.getElementById(\"wifi_scan_form\").submit();");
	printf("}");

	printf("function close_wifi_popup(){");
	printf("document.getElementById(\"wifi_scan\").value = \"close\";");
	printf("document.getElementById(\"wifi_scan_form\").submit();");
	printf("}");

	printf("function select_wifi(index){");
	printf("document.getElementById(\"form_wifi_selected\"+index).submit();");
	printf("}");

	printf("function changetextbox()");
	printf("{");
	//Ethernet
	printf(" if (document.getElementById(\"mode_eth\").value == \"dhcp\") {");
	//Disabling the fields
	printf("document.getElementById(\"ip_eth\").disabled='true';");
	printf("document.getElementById(\"gateway_eth\").disabled='true';");
	printf("document.getElementById(\"dns_eth\").disabled='true';");
	printf("document.getElementById(\"netmask_eth\").disabled='true';");
	printf("} else {");
	printf("document.getElementById(\"ip_eth\").disabled='';");
	printf("document.getElementById(\"gateway_eth\").disabled='';");
	printf("document.getElementById(\"dns_eth\").disabled='';");
	printf("document.getElementById(\"netmask_eth\").disabled='';");
	printf("}");

	//Wi-Fi
	printf("if (document.getElementById(\"wifi_en\").value == \"disabled\") {");
	//Disabling the fields
	printf("document.getElementById(\"mode_wifi\").disabled='true';");
	printf("document.getElementById(\"ip_wifi\").disabled='true';");
	printf("document.getElementById(\"gateway_wifi\").disabled='true';");
	printf("document.getElementById(\"dns_wifi\").disabled='true';");
	printf("document.getElementById(\"netmask_wifi\").disabled='true';");
	printf("document.getElementById(\"wifi_ap\").disabled='true';");
	printf("document.getElementById(\"wifi_pwd\").disabled='true';");
	printf("document.getElementById(\"wifi_security\").disabled='true';");
	//Hiding the fields
	printf("document.getElementById(\"ip_wifi\").parentNode.parentNode.hidden='true';");
	printf("document.getElementById(\"gateway_wifi\").parentNode.parentNode.hidden='true';");
	printf("document.getElementById(\"dns_wifi\").parentNode.parentNode.hidden='true';");
	printf("document.getElementById(\"netmask_wifi\").parentNode.parentNode.hidden='true';");
	printf("} else {");
	printf("if (document.getElementById(\"mode_wifi\").value == \"dhcp\") {");
	printf("document.getElementById(\"ip_wifi\").disabled='true';");
	printf("document.getElementById(\"ip_wifi\").disabled='true';");
	printf("document.getElementById(\"gateway_wifi\").disabled='true';");
	printf("document.getElementById(\"dns_wifi\").disabled='true';");
	printf("document.getElementById(\"netmask_wifi\").disabled='true';");
	//Hiding the fields
	printf("document.getElementById(\"ip_wifi\").parentNode.parentNode.hidden='true';");
	printf("document.getElementById(\"ip_wifi\").parentNode.parentNode.hidden='true';");
	printf("document.getElementById(\"gateway_wifi\").parentNode.parentNode.hidden='true';");
	printf("document.getElementById(\"dns_wifi\").parentNode.parentNode.hidden='true';");
	printf("document.getElementById(\"netmask_wifi\").parentNode.parentNode.hidden='true';");
	printf("} else {");
	printf("document.getElementById(\"ip_wifi\").disabled='';");
	printf("document.getElementById(\"ip_wifi\").disabled='';");
	printf("document.getElementById(\"gateway_wifi\").disabled='';");
	printf("document.getElementById(\"dns_wifi\").disabled='';");
	printf("document.getElementById(\"netmask_wifi\").disabled='';");
	//Hiding the fields
	printf("document.getElementById(\"ip_wifi\").parentNode.parentNode.hidden='';");
	printf("document.getElementById(\"ip_wifi\").parentNode.parentNode.hidden='';");
	printf("document.getElementById(\"gateway_wifi\").parentNode.parentNode.hidden='';");
	printf("document.getElementById(\"dns_wifi\").parentNode.parentNode.hidden='';");
	printf("document.getElementById(\"netmask_wifi\").parentNode.parentNode.hidden='';");
	printf("}");
	printf("document.getElementById(\"mode_wifi\").disabled='';");
	printf("document.getElementById(\"wifi_ap\").disabled='';");
	printf("document.getElementById(\"wifi_pwd\").disabled='';");
	printf("document.getElementById(\"wifi_security\").disabled='';");
	//Hiding the fields
	printf("document.getElementById(\"wifi_security\").parentNode.parentNode.hidden='';");
	printf("if (document.getElementById(\"wifi_security\").value == \"none\") {");
	printf("document.getElementById(\"wifi_pwd\").disabled='true';");
	printf("document.getElementById(\"wifi_pwd\").parentNode.parentNode.hidden='true';");
	printf("}else{");
	printf("document.getElementById(\"wifi_pwd\").disabled='';");
	printf("document.getElementById(\"wifi_pwd\").parentNode.parentNode.hidden='';}");
	printf("}");

    //GSM
	printf(" if (document.getElementById(\"gsm_en\").value == \"disable\") {");
	printf("document.getElementById(\"gsm_apn\").disabled='true';");
	//printf("document.getElementById(\"sms_service_center\").disabled='true';");
	printf("document.getElementById(\"sms_user1\").disabled='true';");
	printf("document.getElementById(\"sms_user2\").disabled='true';");
	printf("} else {");
	printf("document.getElementById(\"gsm_apn\").disabled='';");
	//printf("document.getElementById(\"sms_service_center\").disabled='';");
	printf("document.getElementById(\"sms_user1\").disabled='';");
	printf("document.getElementById(\"sms_user2\").disabled='';");
	printf("}");

	//HTTP
	printf(" if (document.getElementById(\"http_en\").value == \"disable\") {");
	printf("document.getElementById(\"http_ip\").disabled='true';");
	printf("document.getElementById(\"http_port\").disabled='true';");
	printf("} else {");
	printf("document.getElementById(\"http_ip\").disabled='';");
	printf("document.getElementById(\"http_port\").disabled='';");
	printf("}");

	//MQTT
	printf(" if (document.getElementById(\"mqtt_en\").value == \"disable\") {");
	printf("document.getElementById(\"mqtt_id\").disabled='true';");
	printf("document.getElementById(\"mqtt_topic\").disabled='true';");
	printf("document.getElementById(\"mqtt_url\").disabled='true';");
	printf("document.getElementById(\"mqtt_port\").disabled='true';");
	printf("document.getElementById(\"mqtt_qos\").disabled='true';");
	printf("document.getElementById(\"mqtt_uname\").disabled='true';");
	printf("document.getElementById(\"mqtt_passwd\").disabled='true';");
	printf("} else {");
	printf("document.getElementById(\"mqtt_id\").disabled='';");
	printf("document.getElementById(\"mqtt_topic\").disabled='';");
	printf("document.getElementById(\"mqtt_url\").disabled='';");
	printf("document.getElementById(\"mqtt_port\").disabled='';");
	printf("document.getElementById(\"mqtt_qos\").disabled='';");
	printf("document.getElementById(\"mqtt_uname\").disabled='';");
	printf("document.getElementById(\"mqtt_passwd\").disabled='';");
	printf("}");

#ifdef ENABLE_SCALE_OFFSET
	//ANALOG CHANNEL - CH0
	printf(" if(document.getElementById(\"analog_ch0_en\").value == \"disable\") {");
	printf("document.getElementById(\"analog_ch0_scale\").disabled='true';");
	printf("document.getElementById(\"analog_ch0_offset\").disabled='true';");
	printf("} else {");
	printf("document.getElementById(\"analog_ch0_scale\").disabled='';");
	printf("document.getElementById(\"analog_ch0_offset\").disabled='';");
	printf("}");

	//ANALOG CHANNEL - CH1
	printf(" if (document.getElementById(\"analog_ch1_en\").value == \"disable\") {");
	printf("document.getElementById(\"analog_ch1_scale\").disabled='true';");
	printf("document.getElementById(\"analog_ch1_offset\").disabled='true';");
	printf("} else {");
	printf("document.getElementById(\"analog_ch1_scale\").disabled='';");
	printf("document.getElementById(\"analog_ch1_offset\").disabled='';");
	printf("}");
#endif

	//USB
	printf(" if (document.getElementById(\"usb_en\").value == \"disable\") {");
	printf("document.getElementById(\"usb_port\").disabled='true';");
	printf("} else {");
	printf("document.getElementById(\"usb_port\").disabled='';");
	printf("}");

	//MB Req/Resp
	printf(" if ((document.getElementById(\"mbrw_func_code\").value == \"5\") || \
	             (document.getElementById(\"mbrw_func_code\").value == \"6\") || \
				 (document.getElementById(\"mbrw_func_code\").value == \"10\")){");
	printf("document.getElementById(\"mbrw_submit\").value='Write';");
	printf("document.getElementById(\"mbrw_value\").disabled='';");
	printf("} else {");
	printf("document.getElementById(\"mbrw_submit\").value='Read';");
	printf("document.getElementById(\"mbrw_value\").disabled='true';");
	printf("}");

	printf("}");

	//Changes page based on modbus register configuration mode
	printf("function changeMbDevAddMode(){");
	printf(" if (document.getElementById(\"mb_config_mode\").value == \"regConfFromDb\") {");
	printf("document.getElementById(\"devAddTable\").hidden='true';");
	printf("document.getElementById(\"mb_db_items\").hidden='';");
	printf("var rowCnt = devAddTable.rows.length;");
	printf("while(rowCnt > 1){");
	printf("devAddTable.deleteRow(rowCnt - 1);");
	printf("rowCnt--;}");
	printf("} else {");
	printf("document.getElementById(\"devAddTable\").hidden='';");
	printf("document.getElementById(\"mb_db_items\").hidden='true';");
	printf("addRowInDevAdd();");
	printf("}");
	printf("}");

	//Reboot device
	printf("function rebootDev(){");
	printf("if(confirm(\"Press OK to reboot the device, Click Cancel to cancel\")) {");
	printf("document.getElementById(\"reboot_flag\").value=\"true\";");
	printf("document.getElementById(\"login_btn_form\").submit();");
	printf("}else{");
	printf("document.getElementById(\"reboot_flag\").value=\"nil\";");
	printf("}}");

	printf("function submitNeedsRebootWarning(){");
	printf("window.alert(\"Configuration will be saved and the application will restart automatically to apply the changes.\");");
	printf("}");

	printf("</script>");
}

void include_modbus_page_js()
{
	printf("<script>");

	/*Global variables*/
	printf("var rowcnt = 0;");


	//printf("window.alert(\"Hai\");");

	printf("function delRowInDevAdd(p_this){");
	printf("var p = p_this.parentNode.parentNode;");
	printf("p.parentNode.removeChild(p);}");

	printf("function addRowInDevAdd(){");
	printf("rowcnt = devAddTable.rows.length;");
	printf("if(rowcnt >= 101){");
	printf("window.alert(\"You have reached the maximum number of registers\");");
	printf("return;}");
	printf("var table = document.getElementById(\"devAddTable\");");
	printf("var row = table.insertRow(devAddTable.rows.length);");
	printf("td0 = row.insertCell(0);");
	printf("td1 = row.insertCell(1);");
	printf("td2 = row.insertCell(2);");
	//printf("td3 = row.insertCell(3);");
	printf("td4 = row.insertCell(3);");

	printf("var element0 = document.createElement('input');");
	printf("element0.setAttribute(\"type\", \"number\");");
	printf("element0.setAttribute(\"id\", \"regAddress\"+rowcnt);");
	printf("element0.setAttribute(\"name\", \"regAddress\"+rowcnt );");
	printf("element0.setAttribute(\"style\", \"width: 150px;\" );");//107px
	printf("element0.setAttribute(\"required\", \"true\" );");

	printf("var element1 = document.createElement('select');");
	printf("var option1 = document.createElement(\"option\");");
	printf("var option2 = document.createElement(\"option\");");
	printf("var option3 = document.createElement(\"option\");");
	printf("var option4 = document.createElement(\"option\");");
	printf("var option5 = document.createElement(\"option\");");

	printf("option1.text = \"INT16\";");
	printf("option2.text = \"INT32\";");
	printf("option3.text = \"INT64\";");
	printf("option4.text = \"FP32\";");
	printf("option5.text = \"FP64\";");

	printf("element1.add(option1);");
	printf("element1.add(option2);");
	printf("element1.add(option3);");
	printf("element1.add(option4);");
	printf("element1.add(option5);");
	printf("element1.setAttribute(\"id\", \"regCnt\"+rowcnt);");
	printf("element1.setAttribute(\"name\", \"regCnt\"+rowcnt );");
	printf("element1.setAttribute(\"style\", \"width: 150px;\" );");//1070x
	printf("element1.setAttribute(\"required\", \"true\" );");

	printf("var element2 = document.createElement('input');");
	printf("element2.setAttribute(\"type\", \"text\");");
	printf("element2.setAttribute(\"id\", \"paramName\"+rowcnt);");
	printf("element2.setAttribute(\"name\", \"paramName\"+rowcnt );");
	printf("element2.setAttribute(\"style\", \"width: 133px;\" );");
	printf("element2.setAttribute(\"required\", \"true\" );");

	printf("var element3 = document.createElement('input');");
	printf("element3.setAttribute(\"type\", \"button\");");
	printf("element3.setAttribute(\"value\", \" - \");");
	printf("element3.setAttribute(\"style\", \"width: 40px;\");");//35
	printf("element3.setAttribute(\"onclick\", \"delRowInDevAdd(this)\");");
	printf("element3.setAttribute(\"required\", \"true\" );");

	printf("var element4 = document.createElement('select');");
	printf("var element4_option1 = document.createElement(\"option\");");
	printf("var element4_option2 = document.createElement(\"option\");");
	printf("var element4_option3 = document.createElement(\"option\");");
	printf("var element4_option4 = document.createElement(\"option\");");
	printf("element4_option1.text = \"0x01\";");
	printf("element4_option2.text = \"0x02\";");
	printf("element4_option3.text = \"0x03\";");
	printf("element4_option4.text = \"0x04\";");
	printf("element4.add(element4_option1);");
	printf("element4.add(element4_option2);");
	printf("element4.add(element4_option3);");
	printf("element4.add(element4_option4);");
	printf("element4.setAttribute(\"id\", \"funCode\"+rowcnt);");
	printf("element4.setAttribute(\"name\", \"funCode\"+rowcnt );");
	printf("element4.setAttribute(\"style\", \"width: 120px;\" );");//92px
	printf("element4.setAttribute(\"required\", \"true\" );");

	printf("td0.appendChild(element0);");
	printf("td1.appendChild(element4);");
	printf("td2.appendChild(element1);");
	//printf("td3.appendChild(element2);");
	printf("td4.appendChild(element3);");

	printf("var hiddenField = document.getElementById(\"mbParamCnt\");");
	printf("hiddenField.setAttribute(\"value\", rowcnt);");

	printf("}");

	printf("function popupNewdevAdd(status){");
	printf("if(status==1){");
	printf("document.getElementById(\"popup_fullscreen\").style.display = \"block\";");
	printf("document.getElementById(\"formDevAdd\").style.display = \"block\";");
	printf("addRowInDevAdd();}");
	printf("else{");
	printf("document.getElementById(\"formDevAdd\").style.display = \"none\";");
	printf("document.getElementById(\"popup_fullscreen\").style.display = \"none\";");
	printf("document.getElementById(\"form_mb_dev_refresh\").submit();");
	printf("}}");

	printf("function popupMbResp(status){");
	printf("document.getElementById(\"popupMbResp\").style.display = \"none\";");
	printf("document.getElementById(\"popup_fullscreen\").style.display = \"none\";");
	printf("}");

	printf("function viewDevice(index){");
	printf("document.getElementById(\"mb_dev_action\"+index).value = \"view\";");
	printf("document.getElementById(\"manageDeviceForm\"+index).submit();");
	printf("}");

	printf("function editDevice(index){");
	printf("document.getElementById(\"mb_dev_action\"+index).value = \"edit\";");
	printf("document.getElementById(\"manageDeviceForm\"+index).submit();");
	printf("}");

	printf("function deleteDevice(index){");
	printf("document.getElementById(\"mb_dev_action\"+index).value = \"delete\";");
	printf("document.getElementById(\"manageDeviceForm\"+index).submit();");
	printf("}");

	printf("function swapStatus(index){");
	printf("document.getElementById(\"mb_dev_action\"+index).value = \"swap\";");
	printf("document.getElementById(\"manageDeviceForm\"+index).submit();");
	printf("}");

	printf("function submitNewMbDevAddForm(){");
	printf("window.alert(\"Hai\");");
	printf("document.getElementById(\"mbNewDevAddForm\").submit();");
	printf("}");

	printf("</script>");

}
