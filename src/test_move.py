
import socket
import time



ARDUINO_IP = "192.168.0.255"  # broad cast id
ARDUINO_PORT = 52311

sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
sock.setsockopt(socket.SOL_SOCKET,socket.SO_BROADCAST,1)


print('Programmed gait - Hasith Perera')

gait_file = 'gait_ahe.gait'
stop_delay = 4

file_data = []
with open(gait_file,'r+') as fp:
    file_data = fp.readlines()
    # print(file_data)

stored_cmd = len(file_data)
print(f'steps read: {stored_cmd}')


def decode_cmd(str_in):
    # print(str_in)
    chars = list(str_in)
    # print(chars)

    # return 0t
    
    # decode cmd and send required packet
    if chars[0] == 'd':
        print("# sleep !!")
        if (chars[1] == 's'):
            time.sleep(0.1)
        else:
            time.sleep(stop_delay)
        print("# wake up !! ")
        return 0

    if (chars[0] == '#'):
        return 0
        # print("comment")

    # Halt packet
    if (chars[0] == 'h'):
        data = [65, 30, 67, 67, 68,68,78,78,78,72]
        return bytes(data)

    if chars[0] == 'r':
        print(chars)
        # send record packet
        print("# record sate")
        data = [50, 50, 67, 67, 68,68,78,78,ord('A'),ord('R')]
        return bytes(data)

    # skip new lines
    if(chars[0] == '\n'):
        return 0
    
    if (chars[0] == 'e') :
        print('# Stop')
        return 0

    int_str = str_in.split(',')
    print("# int len:",len(int_str))
    data = [250, 150, 90, 90, 90,68,78,78,78,78]
    j = 0
    for int_text in int_str:
        gait_step_number = int(int_text)
        data[j] = gait_step_number
        j = j + 1


    if (len(int_str) == 6):
        print(f"# valid move. {int_str}\n")
        return bytes(data)

    return 0

    


for line in file_data:
    # print(f'cmd str:{line}')

    # skip over comments
    if line[0]=='#':
        continue

    msg = decode_cmd(line)

    if (msg !=0 ):
        sock.sendto(msg,(ARDUINO_IP, ARDUINO_PORT))
    else:
        pass
        # print("no msg needs to send")
sock.close()
print("End of gait stepper");
    

    

