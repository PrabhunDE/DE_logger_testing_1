/*
 * utils.c
 *
 *  Created on: 20-Jun-2021
 *      Author: anoop
 */
#include <string.h>
#include <stdio.h>
#include "utils.h"

void debug_log(char *data)
{
	FILE *fp = NULL;
	fp = fopen("/tmp/log.txt", "a+");
	if(NULL != fp)
	{
		fprintf(fp, "%s\n", data);
		fclose(fp);
	}
}

void add_html_nbsp(int count)
{
	while(count--)
	{
		printf("&nbsp;");
	}
}

void unencode(char *src, char *last, char *dest)
{
	for(; src != last; src++, dest++)
	if(*src == '+')
	{
		*dest = ' ';
	}
   	else if(*src == '%')
	{
		int code;
		if(sscanf(src+1, "%2x", &code) != 1)
		{
		code = '?';
		}
		*dest = code;
		src +=2;
	}
   	else
	{
     		*dest = *src;
	}
 	*dest = '\n';
 	*++dest = '\0';
}

/**
 * The replace function
 *
 * Searches all of the occurrences using recursion
 * and replaces with the given string
 * @param char * o_string The original string
 * @param char * s_string The string to search for
 * @param char * r_string The replace string
 * @return void The o_string passed is modified
 */
void replace(char * o_string, char * s_string, char * r_string) {
      //a buffer variable to do all replace things
      char buffer[MAXLEN];
      //to store the pointer returned from strstr
      char * ch;

      //first exit condition
      if(!(ch = strstr(o_string, s_string)))
              return;

      //copy all the content to buffer before the first occurrence of the search string
      strncpy(buffer, o_string, ch-o_string);

      //prepare the buffer for appending by adding a null to the end of it
      buffer[ch-o_string] = 0;

      //append using sprintf function
      sprintf(buffer+(ch - o_string), "%s%s", r_string, ch + strlen(s_string));

      //empty o_string for copying
      o_string[0] = 0;
      strcpy(o_string, buffer);
      //pass recursively to replace other occurrences
      return replace(o_string, s_string, r_string);
 }
