/*
 * style.c
 *
 *  Created on: 20-Jun-2021
 *      Author: anoop
 */
#include <stdio.h>

void include_login_page_css()
{
	printf("<style>");
	printf(".login-page { \
								  width: 400px; \
								  padding: 6%% 0 0; \
								  margin: auto; }"
			                );

	printf(".login-form { \
								font-weight: bold; \
								font-family: \"Roboto\", sans-serif; \
								border-radius: 10px 10px 10px 10px; }"
							);

	printf(".form .logError { \
								 font-size: 12px; \
								 color: #FF0000; \
								 padding-bottom: 8%%; }"
							);
	printf(".form .login-form { \
	  							  position: relative; \
								  z-index: 1; \
								  background: #F4F2F1; \
								  max-width: 360px; \
								  margin: 0 auto 100px; \
								  padding: 45px; \
								  text-align: center; \
								  box-shadow: 0 0 30px 0 rgba(0, 0, 0, 0.2), 0 10px 10px 0 rgba(0, 0, 0, 0.24);}"
							);

	printf(".form input { \
								  border-radius: 10px 10px 10px 10px; \
								  background: #C2CEE3; \
								  width: 100%%; \
								  border: 2px; \
								  margin: 0 0 15px; \
								  padding: 15px; \
								  box-sizing: border-box; \
								  font-size: 14px;}"
							);

	printf(".form button { \
								  border-radius: 10px 10px 10px 10px; \
								  background-color: #009ACD; \
								  width: 100%%; \
								  padding: 15px; \
								  color: #FFFFFF; \
								  font-size: 14px; \
								  -webkit-transition: all 0.3 ease; \
								  transition: all 0.3 ease; \
								  cursor: pointer;}"
			);
	printf(".form button:hover,.form button:active,.form button:focus { \
							 	  background: #56baed;}"
							);
	printf("h2 { \
								  text-align: center; \
								  color: #FFFFFF; }"
							);

	printf("body { \
		background-color: #f1f1fe;}"// DE : #f1f1fe; IST : #33E5FF
							);

	printf("</style>");
}

void include_config_page_css()
{
	printf("<style>");

	printf("body {font-family: unset;background-color: #f1f1f1;}"); //DE
	//printf("body {font-family: unset;background-color: #33E5FF;}"); //IST

	/* Style the tab */
	printf(".tab { \
	overflow: hidden;\
	border: 2px solid #ddd;\
	background-color: #f1f1f1;\
	border-radius:8px 8px 0 0;\
	margin-left: 250px;\
	margin-top: -1px;\
	margin-bottom: -2px;\
	width: 990px;\
	}");

	/* Style the sub tab (Tabs within a tab)*/
	printf(".subtab { \
	overflow: hidden;\
	border: 2px solid #ddd;\
	background-color: #f1f1f1;\
	margin-left: -22px;\
	width: 989px;\
	margin-top: -14px;\
	margin-bottom: -2px;\
	}");

	/* Style the buttons inside the tab */
	printf(".tab button{\
	background-color: inherit;\
	float: left;\
	border: none;\
	outline: none;\
	cursor: pointer;\
	padding: 14px 16px;\
	transition: 0.3s;\
	font-size: 17px;\
	font-weight: bold;\
	width: 141px;\
	}");

	printf(".subtab button{\
	background-color: inherit;\
	float: left;\
	border: none;\
	outline: none;\
	cursor: pointer;\
	padding: 14px 16px;\
	transition: 0.3s;\
	font-size: 14px;\
	font-weight: bold;\
	width: 149px;\
	}");

	/* Change background color of buttons on hover */
	printf(".tab button:hover, .subtab button:hover{\
	background-color: #ddd;\
	}");

	/* Create an active/current tablink class */
	printf(".tab button.active, .subtab button.active{\
	background-color: #a6c6ed;\
	}");

	/* Style the tab content */
	printf(".tabcontent {\
	display: none;\
	padding: 12px 20px;\
	border: 2px solid #ddd;\
	border-top: 10px;\
	background-color: #ffffff;\
	border-radius: 0 0 8px 8px;\
	margin-left: 250px;\
	width: 950px;\
	}");

	printf(".subtabcontent {\
	display: none;\
	padding: 12px 20px;\
	border: 2px solid #ddd;\
	border-top: 10px;\
	background-color: #ffffff;\
	border-radius: 0 0 8px 8px;\
	margin-left: -21px;\
	margin-bottom: -150px;\
	width: 950px;\
	}");

	printf(".tabhead {\
	border-color:  #ddd;\
	border-style: solid;\
	border-width: 2px;\
	height: 60px;\
	background-color: #f1f1f1;\
 	border-radius: 6px;\
	margin-left: 250px;\
	width: 990px;\
	margin-top: 40px;\
    }");

	printf(".tablogout {\
	border-color:  #ccc;\
	border-style: solid;\
	border-width: 3px;\
	width: 110px;\
	height: 60px;\
	display: inline-block;\
    	}");

	printf("#mainHead {\
	font-weight: bold;\
	font-size: 20px;\
	position: absolute;\
	margin-top:20px;\
	margin-left:100px;\
    	}");
	
	printf("input {\
    border: 2px solid #ddd;\
    border-radius: 10px;\
    height: 30px;\
    width: 208px;\
	}");

	printf("table { \
	font-family: Arial, Helvetica, sans-serif; \
	border-collapse: collapse; \
	width: 100%%; \
	}");

	printf("table td, table th { \
	border: 1px solid #ddd; \
	padding: 8px; \
	}");

	printf("table tr:hover {background-color: #f2f2f2;}");
	printf("table th { \
	padding-top: 25px; \
	padding-bottom: 25px; \
	text-align: center; \
	background-color: #f2f2f2; \
	color: black; \
	}");

	printf(".footer {\
	position: fixed;\
	left: 0;\
	bottom: 0;\
	height: 25px;\
	background-color: black;\
	color: white;\
	text-align: center;\
	font-size:10px;\
    	}");

	printf("input{\
		border-radius: 10px;\
		height: 30px;\
		width: 208px;\
    }");

	printf("select{\
		border-radius: 10px;\
		height: 30px;\
		width: 208px;\
    }");

	printf(".formPopup {\
      display: none;\
	  padding: 16px;\
	  padding-top: 0px;\
      position: absolute;\
      left: 50%%;\
      top: 12%%;\
      transform: translate(-50%%, 25px);\
      border: 3px solid #ddd;\
      z-index: 9;\
	  background-color: #f1f1f1;\
	  width: 548px;\
    }");

	printf(".fullscreenContainer {\
	  display: none;\
	  position: absolute;\
	  top: 0;\
	  bottom: 0;\
	  left: 0;\
	  right: 0;\
	  background: rgba(90, 90, 90, 0.5);\
	  height:100%%;\
	}");

	printf(".formPopupContainer {\
      max-width: 548px;\
      padding: 0px;\
      background-color: #f1f1f1;\
    }");

	printf(".mbSelectBbox {\
      width: 106px;\
	  float: left;\
	  text-align: center;\
	  padding-right : 39px;\
    }");

	printf("</style>");

}
