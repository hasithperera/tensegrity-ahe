import socket
import time

ARDUINO_IP = "192.168.0.255"  # broad cast id
ARDUINO_PORT = 52311

sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
sock.setsockopt(socket.SOL_SOCKET,socket.SO_BROADCAST,1)


strut_id = 0
while(1):
    msg = input("Enter strut ID: ")
    try:
        strut_id = int(msg)
    except:
        pass

    if (strut_id>3):
        print('Error invalid strut id')
    else:
        break


while True:
    data = [65,65,78,78,78,78,78,78,78,72] #default cmd
    msg=bytes(data)
    message = input(f"{strut_id}>")

    csv_line = message.split(',')
    if (len(csv_line)==6):
        print('# fill move cmd')
        i = 0 
        for int_txt in csv_line:
            
            data[i] = int(int_txt)
            print(i,data[i])
            i = i + 1
        print(msg)
        data[9] = 78 # change to make it move non H
        msg=bytes(data)
    print(msg)

    try:
        msg_int = int(message)

        print('passed int to single int')
        # test packet compatibility individual testing of motors
        data[7] = ord(f'{strut_id}')
        if (msg_int>=1000):
            msg_int = msg_int - 1000
            print(f'mtrB:{msg_int}');
            data[strut_id*2+1] = msg_int #mtr0B
            data[9]=ord('T')
            data[8] = ord('1')
        
        else:
            print(f'mtrA:{msg_int}')
            data[strut_id*2] = msg_int #mtr0A
            data[9]=ord('T')
            data[8] = ord('0')
        msg=bytes(data)
        
    except:
        pass

    # if (','):
    #     print('two cmds detected')
   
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

    if message.lower() == "v":
            data = [250, 150, 67, 67, 68,68,78,ord('V'),ord('0'),ord('R')]
            print('Vibe test packet');
            msg=bytes(data)

    if message.lower() == "r":
        data = [50, 50, 67, 67, 68,68,78,78,ord('A'),ord('R')]
        print('Record state')
        msg=bytes(data)

    if message.lower() == "c":
        data = [200, 200, 200, 200, 200,200,78,78,78,78]
        print('Record state')
        msg=bytes(data)
    if message.lower() == "g":
        data = [130, 150, 170, 190, 184,200,78,78,78,78]
        print('Record state')
        msg=bytes(data)

    if message.lower() == "i":
        # init mode
        #aaaaAsBBmI
        strut =  input("strut_id: ")
        cnta = input("a length(mm): ")
        cntb = input("b length(mm): ")
        data = f"{int(int(cnta)*23.33):0>4}A{int(strut)}BB0I".encode()
        msg=bytes(data)
        
        sock.sendto(
                msg,
                (ARDUINO_IP, ARDUINO_PORT)
            )
        data = f"{int(int(cntb)*23.33):0>4}A{int(strut)}BB1I".encode()
        msg=bytes(data)
        

    print('send data')
    # Send UDP packet
    sock.sendto(
        msg,
        (ARDUINO_IP, ARDUINO_PORT)
    )


sock.close()

