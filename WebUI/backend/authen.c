/*
 * authen.c
 *
 *  Created on: 21-Jun-2021
 *      Author: anoop
 */

#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <stdbool.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <dirent.h>
#include <errno.h>
#include "../utils/utils.h"

int authenticate_system(char *username, char *password);

bool get_auth_vaiables(char username[CREDEN_LEN], char password[CREDEN_LEN], char *data)
{
	char *token = NULL;

	if(NULL == data)
	{
		return false;
	}

	token = strtok(data,"=,");
	if(NULL == strstr(token,"u_name"))
		return false;
	token = strtok(NULL,"=,");
	strcpy(username,token);

	token = strtok(NULL,"=,");
	if(NULL == strstr(token,"p_word"))
		return false;
	token = strtok(NULL,"=,");
	strcpy(password,token);

	if(NULL == username || NULL == password)
	{
		return false;
	}

	password[strlen(password) - 1] = '\0';

	return true;
}



int main(void)
{
	char *lenstr;
	char input[MAXINPUT] = { 0 };
	char data[MAXINPUT] = { 0 };
	char username[CREDEN_LEN] = { 0 };
	char password[CREDEN_LEN] = { 0 };
	long len = 0;

	printf("%s%c%c\n",
	"Content-Type:text/html;charset=iso-8859-1",13,10);
	printf("<html>");
	printf("<TITLE>Auth</TITLE>\n");

	printf("<head>");
	printf("<script>");
	printf("function autosubmit() {");
	printf("document.getElementById(\"InvalidAuth\").submit();}");
	printf("</script>");
    	printf("</head>");

	lenstr = getenv("CONTENT_LENGTH");

	printf("<body onload=\"autosubmit();\">");

	if(lenstr == NULL || sscanf(lenstr,"%ld",&len)!=1 || len > MAXLEN)
	{
  		printf("<P>Error in invocation - wrong FORM probably.");
		return 0;
	}
	else
	{
  		fread(input, 1, len+1, stdin);
		unencode(input, input+len, data);
   		replace(data, "&", ",");

		if(!get_auth_vaiables(username, password, data))
		{
				printf("<form action=\"login.cgi\" id=\"InvalidAuth\" method=\"POST\">");
				printf("<input type=\"hidden\" name=\"fail\" value=\"invalidauth\">");
				printf("</form>");
		}

		if(0 == strcmp(username, "admin"))
		{
			//if(authenticate_system("root" ,password))
			if(0 == strcmp(password, "admin"))
			{
				printf("<form action=\"config.cgi\" id=\"InvalidAuth\" method=\"POST\">");
				printf("<input type=\"hidden\" name=\"success\" value=\"validauth\">");
				printf("</form>");
			}
			else
			{
				printf("<form action=\"login.cgi\" id=\"InvalidAuth\" method=\"POST\">");
				printf("<input type=\"hidden\" name=\"fail\" value=\"invalidauth\">");
				printf("</form>");
			}
		}
		else
		{
			printf("<form action=\"login.cgi\" id=\"InvalidAuth\" method=\"POST\">");
			printf("<input type=\"hidden\" name=\"fail\" value=\"invalidauth\">");
			printf("</form>");
		}

		printf("</div>");

  	}

	printf("</body>");
	printf("</html>");
	return 0;
}

