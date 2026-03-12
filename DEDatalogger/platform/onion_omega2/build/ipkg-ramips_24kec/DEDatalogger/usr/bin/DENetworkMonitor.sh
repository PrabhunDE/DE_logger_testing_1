#!/bin/sh
# 30 second init delay for the GSM module to be ready
echo "Waiting 30 seconds for the GSM module to become ready"
sleep 30
echo "Restarting network"
/etc/init.d/network restart
while true
do
	echo "Waiting 30 seconds for ping check"
	sleep 30
	echo "Checking ping to 8.8.8.8"
	if ping -c 1 8.8.8.8 &> /dev/null
	then
		echo "ping successfull"
		echo "Checking ping to 10.8.0.1"
		if ping -c 1 10.8.0.1 &> /dev/null
		then
			echo "ping successfull"
		else
			echo "Ping failed! Restarting openvpn..."
			/etc/init.d/openvpn restart
		fi
	else
		echo "ping failed!"
		echo "Checking whether ppp has ip address or not"
		if /sbin/ifconfig eth0 &> /dev/null
		then
			echo "3g-hologram interface have ip address"
			echo "Restarting openvpn service"
		else
			echo "3g-hologram interface is not having ip address"
			echo "Restarting network"
			/etc/init.d/network restart
		fi
	fi
done