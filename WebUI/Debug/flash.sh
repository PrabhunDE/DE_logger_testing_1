#!/bin/bash
sudo cp * /usr/lib/cgi-bin/
sudo chmod 777 /usr/lib/cgi-bin/ -R
sudo chmod u+s /usr/lib/cgi-bin/ -R
echo "Done!"
