/*
 * authenticate.c
 *
 *  Created on: 21-Jun-2021
 *      Author: anoop
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#if ! defined(__sun)
//#define _BSD_SOURCE     /* Get getpass() declaration from <unistd.h> */
#ifndef _XOPEN_SOURCE
#define _XOPEN_SOURCE   /* Get crypt() declaration from <unistd.h> */
#endif
#endif
#define _GNU_SOURCE
#include <crypt.h>
#include <unistd.h>
#include <limits.h>
#include <pwd.h>
#include <shadow.h>
#include "tlpi_hdr.h"

int authenticate_system(char *username, char *password)
{
	char *encrypted, *p;
    	struct passwd *pwd;
    	struct spwd *spwd;
    	Boolean authOk;

    	pwd = getpwnam(username);
    	if (pwd == NULL)
        {
		printf("couldn't get password record\n");
		return 0;
	}
    	spwd = getspnam(username);
    	if (spwd == NULL && errno == EACCES)
        {
		printf("no permission to read shadow password file\n");
		return 0;
	}

    	if (spwd != NULL)           /* If there is a shadow password record */
       		pwd->pw_passwd = spwd->sp_pwdp;     /* Use the shadow password */

    	encrypted = crypt(password, pwd->pw_passwd);
    	for (p = password; *p != '\0'; )
        	*p++ = '\0';

    	if (encrypted == NULL)
        {
		printf("crypt\n");
		return 0;
	}

    	authOk = strcmp(encrypted, pwd->pw_passwd) == 0;
    	if (!authOk) {
       		//printf("Incorrect password\n");
		return 0;
    	}

	return 1;
}

