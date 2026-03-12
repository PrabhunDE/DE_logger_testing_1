#!/bin/sh

#echo "Openwrt toolchain root : " $1
cd  ../platform/onion_omega2/build/ipkg-ramips_24kec/DEDatalogger/CONTROL;

chmod 644 control; 

echo "Creating postint file for openwrt package"
(
	echo "#!/bin/sh";  
	echo "[ \"\${IPKG_NO_SCRIPT}\" = \"1\" ] && exit 0"; 
	echo ". \${IPKG_INSTROOT}/lib/functions.sh"; 
	echo "default_postinst \$0 \$@"; 
) > postinst; 

echo "Creating prerm file for openwrt package"
( 
	echo "#!/bin/sh"; 
	echo ". \${IPKG_INSTROOT}/lib/functions.sh"; 
	echo "default_prerm \$0 \$@"; 
) > prerm; 
chmod 0755 postinst prerm;  

echo
echo "Copying DEDatalogger binary.."
cp ../../../../../../Debug/DEDatalogger ../usr/bin/;

echo "Copying shared libraries : modbus, mqtt"
cp ../../../../../../libraries/modbus/* ../usr/lib/;
cp ../../../../../../libraries/mqtt/* ../usr/lib/;

chmod +x ../usr/bin/DEDatalogger

rm -rf IPKG_BUILD.*

echo "Packing DEDatalogger.."
cd ../../
$1/scripts/ipkg-build -c -o 0 -g 0  DEDatalogger .;
mv *.ipk ../../../../Debug/
echo "Completed"
