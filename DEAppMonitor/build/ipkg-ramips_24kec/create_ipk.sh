#!/bin/sh

#echo "Openwrt toolchain root : " $1
cd  ../build/ipkg-ramips_24kec/DEAppMonitor/CONTROL;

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

echo "Copying DEAppMonitor binary.."

cp ../../../../Debug/DEAppMonitor ../usr/bin;

chmod +x ../usr/bin/DEAppMonitor

rm -rf IPKG_BUILD.*

echo "Packing DEAppMonitor.."

cd ../../

$1/scripts/ipkg-build -c -o 0 -g 0  DEAppMonitor .;

mv *.ipk ../../Debug

echo "Completed"
