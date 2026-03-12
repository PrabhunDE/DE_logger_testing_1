/*
 * login.c
 *
 *  Created on: 20-Jun-2021
 *      Author: anoop
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../css/style.h"
#include "../utils/utils.h"

int main()
{
	char *lenstr;
	char input[MAXINPUT] = { 0 };
	char data[MAXINPUT] = { 0 };
	long len = 0;
	int reboot_flag = 0;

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
	}

	printf("<html>");

	printf("<head>");

	printf("<script type = \"text/javascript\" >");
	printf("function preventBack(){window.history.forward();}");
	printf("setTimeout(\"preventBack()\", 0);");
	printf("window.onunload=function(){null};");
	printf("</script>");

	printf("<title>Distributed Energy</title>");
	printf("<link rel=\"icon\" href=\"../images/logo.png\">");

	include_login_page_css();

	printf("<script>");
	printf("window.history.forward();");
	printf("function noBack() {");
	printf("window.history.forward();}");
	printf("</script>");

	printf("</head>");

	printf("<body>");

	printf("<script>");
	printf("window.location.hash=\"device-conf-login\";");
	printf("window.location.hash=\"Again-Device-conf-login\";");
	printf("window.onhashchange=function(){window.location.hash=\"device-conf-login\";}");
	printf("</script>");

	printf("<div class=\"login-page\">");
	printf("<img src=\"../images/logo.png\" style=\"margin-top:-40px;margin-left:91px;width:187px;height:150px;position:absolute;\">");

	printf("<div class=\"form\" style=\"padding-top: 129px;\">");
	printf("<form class=\"login-form\" action=\"authen.cgi\" method=\"POST\">");
	printf("<div class=\"logError\" id=\"loginError\"></div>");
	printf("<input type=\"text\" id=\"u_name\" name=\"u_name\" required maxlength='32' minlength='4' placeholder=\"Username\"/>");
	printf("<input type=\"password\" id=\"p_word\" name=\"p_word\" required maxlength='16' minlength='4' placeholder=\"Password\"/>");
    printf("<button>Login</button>");
    printf("</form>");
    printf("</div>");
    printf("</div>");

    printf("<script>");
	if(NULL != strstr(data,"fail=invalidauth"))
	{
		printf("document.getElementById(\"loginError\").innerHTML = \"Invalid username and/or password!<BR> Please try again.\";");
		printf("document.getElementById(\"loginError\").style.color = 'red';");
	}
	else if(NULL !=strstr(data,"reboot_flag=true"))
	{
		printf("document.getElementById(\"loginError\").innerHTML = \"Configuration updated succesfully.<br>Device is rebooting.<br>Please try to login after 2 minutes.\";");
		printf("document.getElementById(\"loginError\").style.color = 'green';");
		reboot_flag = 1;
	}
	printf("</script>");

	printf("</body>");
	printf("</html>");

	if(reboot_flag)
	{
		system("reboot");
	}

	return 0;
}
