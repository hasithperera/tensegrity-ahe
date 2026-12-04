''' Author: Hasith Perera (ke8tje@gmail.com)


Todo list:
 - Basic mqtt data input from all topics 

'''

import paho.mqtt.client as mqtt
import time 
from udp_plotter import fwd_exp_id

BROKER = "127.0.0.1"
PORT = 1883
TOPIC = "#"


log_file = './data/PID_log_mqtt_{}.csv'
exp_id_log = './data/expid.log'




# Called when connected to broker
def on_connect(client, userdata, flags, reason_code, properties):
    print("Connected with result:", reason_code)

    client.subscribe(TOPIC)
    print(f"Subscribed to {TOPIC}")

# Called when a message arrives



if __name__=='__main__':

    exp_id = fwd_exp_id()

    with open(log_file.format(exp_id),'w+') as fp:
    # Create MQTT client
        client = mqtt.Client(mqtt.CallbackAPIVersion.VERSION2,client_id="python_subscriber")
        print("MQTT data rx")

        def on_message(client, userdata, msg):
            # print(f"Topic: {msg.topic}")
            
            if  'acc' in msg.topic:
                if 'json' in msg.topic:
                    return
                data = msg.payload.decode('utf-8').split(',')
                client.publish(f"{msg.topic}/json", f'{{"x":{data[0]},"y":{data[1]},"z":{data[2]}}}')


            
            print(f"mqtt:{msg.payload.decode('utf-8')}")
            
            fp.write(f"{time.time()},{msg.payload.decode('utf-8')}\n")

        client.on_connect = on_connect
        client.on_message = on_message

        # Connect
        client.connect(BROKER, PORT, 200)

        # Continuously listen for messages
        try:
            client.loop_forever()
        except:
            print("Excitting loop")
    