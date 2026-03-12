/*
 * mb_read_write.c
 *
 *  Created on: 30-Dec-2021
 *      Author: innostech
 */

#include <stdio.h>
#include "../css/style.h"
#include "../js/script.h"
#include "../utils/utils.h"

void include_mb_read_write_html()
{
	printf("<style>");
	printf(".mbRWSelectBbox {\
      width: 80px;\
	  float: left;\
	  text-align: center;\
	  padding-right : 30px;\
    }");
	printf("</style>");

	printf("<div id=\"MBReadWrite\" style=\"height:370px\" class=\"subtabcontent\">");
	printf("<form action=\"config.cgi\" id=\"mb_readwrite\" method=\"POST\">");
	printf("<div class=\"mbRWSelectBbox\">");
	printf("<h5 style=\"height: 0px;\">Slave ID</h5>");
	printf("<input style=\"width:83px; background-color: #ffffff\" type=\"number\" min=\"0\" max=\"255\" required name=\"mbrw_slave_id\" maxlen=\"32\">");
	printf("</div>");

	printf("<div class=\"mbRWSelectBbox\">");
	printf("	<h5 style=\"height: 0px;\">Baud rate</h5>");
	printf("	<select style=\"width: 84px; text-align: center; background-color: #f1f1f1\" id=\"mbrw_baudrate\" name=\"mbrw_baudrate\" onChange=changetextbox();>");
	printf("		<option value=\"1200\">1200</option>");
	printf("		<option value=\"4800\">4800</option>");
	printf("		<option selected=\"selected\" value=\"9600\">9600</option>");
	printf("		<option value=\"19200\">19200</option>");
	printf("		<option value=\"38400\">38400</option>");
	printf("		<option value=\"57600\">57600</option>");
	printf("		<option value=\"115200\">115200</option>");
	printf("	</select>");
	printf("</div>");

	printf("<div class=\"mbRWSelectBbox\">");
	printf("	<h5 style=\"height: 0px;\">Data Bit<h5>");
	printf("	<select style=\"width: 84px; text-align: center; background-color: #f1f1f1\" id=\"mbrw_data_bit\" name=\"mbrw_data_bit\" onChange=changetextbox();>");
	printf("		<option value=\"5\">5</option>");
	printf("		<option value=\"6\">6</option>");
	printf("		<option value=\"7\">7</option>");
	printf("		<option selected=\"selected\" value=\"8\">8</option>");
	printf("	</select>");
	printf("</div>");

	printf("<div style=\"height:97px\"></div>");

	printf("<div class=\"mbRWSelectBbox\">");
	printf("	<h5 style=\"height: 0px;\">Stop Bit</h5>");
	printf("	<select  style=\"width: 84px; text-align: center;; background-color: #f1f1f1\" id=\"mbrw_stop_bit\" name=\"mbrw_stop_bit\" onChange=changetextbox();>");
	printf("		<option selected=\"selected\" value=\"1\">1</option>");
	printf("		<option value=\"2\">2</option>");
	printf("	</select>");
	printf("</div>");

	printf("<div class=\"mbRWSelectBbox\">");
	printf("	<h5 style=\"height: 0px;\">Parity</h5>");
	printf("	<select style=\"width: 84px; text-align: center; background-color: #f1f1f1\" id=\"mbrw_parity\" name=\"mbrw_parity\" onChange=changetextbox();>");
	printf("		<option selected=\"selected\" value=\"none\">none</option>");
	printf("		<option value=\"even\">even</option>");
	printf("		<option value=\"odd\">odd</option>");
	printf("	</select>");
	printf("</div>");

	printf("<div style=\"padding-left:0px\" class=\"mbRWSelectBbox\">");
	printf("	<h5 style=\"height: 0px;\">Fun Code<h5>");
	printf("	<select style=\"width: 84px; text-align: center; background-color: #f1f1f1\" id=\"mbrw_func_code\" name=\"mbrw_func_code\" onChange=changetextbox();>");
	printf("		<option selected=\"selected\" value=\"1\">0x01</option>");
	printf("		<option value=\"2\">0x02</option>");
	printf("		<option value=\"3\">0x03</option>");
	printf("		<option value=\"4\">0x04</option>");
	printf("		<option value=\"5\">0x05</option>");
	printf("		<option value=\"6\">0x06</option>");
	printf("		<option value=\"10\">0x10</option>");
	printf("	</select>");
	printf("</div>");

	printf("<div style=\"height:97px\"></div>");

	printf("<div class=\"mbRWSelectBbox\">");
	printf("<h5 style=\"height: 0px;\">Address</h5>");
	printf("<input style=\"width:83px; background-color: #ffffff\" type=\"number\" min=\"0\" step=\"1\" required name=\"mbrw_address\" maxlen=\"32\">");
	printf("</div>");

	printf("<div class=\"mbRWSelectBbox\">");
	printf("	<h5 style=\"height: 0px;\">Type<h5>");
	printf("	<select style=\"width: 84px; text-align: center; background-color: #f1f1f1\" id=\"mbrw_data_type\" name=\"mbrw_data_type\" onChange=changetextbox();>");
	printf("	<option selected=\"selected\" value=\"INT16\">INT16</option>");
	printf("	<option value=\"INT32\">INT32</option>");
	printf("	<option value=\"INT64\">INT64</option>");
	printf("	<option value=\"FP32\">FP32</option>");
	printf("	<option value=\"FP64\">FP64</option>");
	printf("	</select>");
	printf("</div>");

	printf("<div class=\"mbRWSelectBbox\">");
	printf("<h5 style=\"height: 0px;\">Value</h5>");
	printf("<input style=\"width:83px; background-color: #ffffff\" type=\"number\" min=\"0\" step=\"0.0001\" required id=\"mbrw_value\" name=\"mbrw_value\" maxlen=\"32\">");
	printf("</div>");

	printf("<div style=\"height:90px\"></div>");

	printf("<div style=\"margin-left:-117px; padding-top:44px\" class=\"mbRWSelectBbox\">");
	printf("<input id=\"mbrw_submit\" style=\"width:100px; background-color: ##d7e0da; border-radius:0Px\" value=\"action\" type=\"submit\">");
	printf("</div>");

	printf("</form>");
	printf("</div>");
}


