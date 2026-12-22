import socket,sys,time
for f in sys.argv[1:]:
    s=socket.create_connection(('127.0.0.1',3505));s.sendall(b'USERID  CMSUSER\n'+open(f,'rb').read());s.close();time.sleep(2)
