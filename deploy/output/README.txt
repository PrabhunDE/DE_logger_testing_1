DEDatalogger deploy package
--------------------------
Copy to Omega (replace <Omega_IP> with device IP):

  scp DEDatalogger root@<Omega_IP>:/usr/bin/DEDatalogger
  scp init.d_DEDatalogger root@<Omega_IP>:/etc/init.d/DEDatalogger
  ssh root@<Omega_IP> chmod +x /usr/bin/DEDatalogger /etc/init.d/DEDatalogger
  ssh root@<Omega_IP> /etc/init.d/DEDatalogger enable
  ssh root@<Omega_IP> /etc/init.d/DEDatalogger start

Device config: copy device.conf.example to Omega as /etc/Datalogger/settings/device.conf
