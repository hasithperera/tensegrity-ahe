import socket
import time

ARDUINO_IP = "192.168.1.255"  # broad cast id
ARDUINO_PORT = 52311

sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
sock.setsockopt(socket.SOL_SOCKET,socket.SO_BROADCAST,1)


while True:
    data = [65,65,78,78,78,78,78,78,78,72] #default cmd
    msg=bytes(data)
    message = input("Enter message (q to quit): ")


    try:
        msg_int = int(message)
        
        # test packet compatibility individual testing of motors
        if (msg_int>=1000):
            msg_int = msg_int - 1000
            print(f'mtrB:{msg_int}');
            data[1] = msg_int #mtr0B
            data[9]=ord('T')
            data[8] = ord('1')
        else:
            print(f'mtrA:{msg_int}')
            data[0] = msg_int #mtr0A
            data[9]=ord('T')
            data[8] = ord('0')
        msg=bytes(data)
        
    except:
        pass
   
    if message.lower() == "q":
        break

    if message.lower() == "h":
            #H = 72
            data = [65, 30, 67, 67, 68,68,78,78,78,72]
            msg=bytes(data)

    if message.lower() == "s":
        data = [65, 30, 67, 67, 68,68,78,78,78,78]
        msg=bytes(data)

    if message.lower() == "f":
        data = [250, 150, 67, 67, 68,68,78,78,78,78]
        msg=bytes(data)

    if message.lower() == "r":
        data = [50, 50, 67, 67, 68,68,78,78,78,78]
        msg=bytes(data)
    if message.lower() == "i":
        #aaaaAsBBmI
        strut =  input("strut_id: ")
        cnta = input("a length(mm): ")
        cntb = input("b length(mm): ")
        data = f"{cnta:0>4}A0BB0I".encode()
        msg=bytes(data)
        
        sock.sendto(
                msg,
                (ARDUINO_IP, ARDUINO_PORT)
            )
        data = f"{cntb:0>4}A0BB1I".encode()
        msg=bytes(data)
        

    # Send UDP packet
    sock.sendto(
        msg,
        (ARDUINO_IP, ARDUINO_PORT)
    )


sock.close()

