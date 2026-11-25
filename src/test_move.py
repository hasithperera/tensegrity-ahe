
import socket
import time

import paho.mqtt.client as mqtt


ARDUINO_IP = "192.168.0.255"  # broad cast id
ARDUINO_PORT = 52311

sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
sock.setsockopt(socket.SOL_SOCKET,socket.SO_BROADCAST,1)

global_state = [0,0,0,0,0,0]

def fill_state(msg_data):
    global global_state
    ext_data = msg_data.split(',')
    global_state[int(ext_data[0])*2] = int(int(ext_data[1])/23.33)
    global_state[int(ext_data[0])*2+1] = int(int(ext_data[2])/23.3)

def on_msg(client, userdata, msg):
    msg_data = msg.payload.decode('utf-8')
    print("# :",msg.topic+" "+msg_data)
    fill_state(msg_data)


def check_all_alive():
    global global_state
    print(global_state)
    for i in global_state:
        if (i==0):
            return 0

    global_state = [0,0,0,0,0,0]
    return 1



def on_conn(client, userdata, flags, reason_code, properties):
    print(f"# mqtt: Connected with result code {reason_code}")

    client.subscribe("ahe/state")


mqtt_ip = "192.168.0.100"
mqtt_port = 1883

client = mqtt.Client(mqtt.CallbackAPIVersion.VERSION2,client_id="test_mover")
client.on_connect = on_conn
client.on_message = on_msg
print('Programmed gait - Hasith Perera')


client.connect(mqtt_ip, mqtt_port, 200)
client.loop_start()

gait_file = 'gait_ahe.gait'
stop_delay = 3.5

file_data = []
with open(gait_file,'r+') as fp:
    file_data = fp.readlines()
    # print(file_data)

stored_cmd = len(file_data)
print(f"# file:{file_data}")
print(f'# steps read: {stored_cmd}')


def decode_cmd(str_in):
    # print(str_in)
    chars = list(str_in)
    # print(chars)

    # return 0t
    
    # decode cmd and send required packet
    if chars[0] == 'd':
        print("# sleep !!")
        if (chars[1] == 's'):
            time.sleep(1)
            if (check_all_alive()>0):
                print("# ALL STRUTS ACTIVE")
            else:
                print("# ERROR CHECK STRUTS")
                exit()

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
    # print("# int len:",len(int_str))
    data = [250, 150, 90, 90, 90,68,78,78,78,78]
    j = 0
    for int_text in int_str:
        if(j<=5):
            try:
                gait_step_number = int(int_text)
            except:
                pass
        else:
            print(f"comment:{int_text}")
            break        
        data[j] = gait_step_number
        j = j + 1



    if (len(int_str) >= 6):
        print(f"# valid move. {data[:6]}\n")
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


# print('# Closed by user')ß
client.loop_stop()

sock.close()
print("End of gait stepper");
    

    

