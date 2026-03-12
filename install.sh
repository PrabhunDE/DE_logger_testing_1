#!/bin/sh

TARBALL=./Datalogger.tar

if [ -f "$TARBALL" ];
then
    echo "Extracting pacakges"
    tar -xvf $TARBALL --warning=no-timestamp
    if [ $? -eq 0 ]
    then
        cd build/packages
        if [ $? -eq 0 ]
        then
            echo "Moving /www/index.html to /www/index.html.old"
            mv /www/index.html /www/index.html.old 2>/dev/null
            echo "Checking whether DEDatalogger pacakge is already installed"
            if [ -f  /etc/init.d/DEDatalogger ]
            then
                opkg remove DEDatalogger
            else
                echo "Not installed"
            fi
            echo "Checking whether DEAppMonitor pacakge is already installed"
            if [ -f  /etc/init.d/DEAppMonitor ]
            then
                opkg remove DEAppMonitor
            else
                echo "Not installed"
            fi
            echo ""
            echo "Installing DEDatalogger package..."
            opkg install DEDatalogger*
            echo ""
            echo "Installing DEAppMonitor package..."
            opkg install DEAppMonitor*
            echo "Done!"
        fi
    else
        echo "Failed to extract the package!"
    fi
else
    echo "$TARBALL not found!"
fi