''' Author: Hasith Perera (ke8tje@gmail.com)


Todo list:
 - Basic mqtt data input from all topics 

'''

import paho.mqtt.client as mqtt

BROKER = "127.0.0.1"
PORT = 1883
TOPIC = "ahe/+/acc"

# Called when connected to broker
def on_connect(client, userdata, flags, reason_code, properties):
    print("Connected with result:", reason_code)

    client.subscribe(TOPIC)
    print(f"Subscribed to {TOPIC}")

# Called when a message arrives
def on_message(client, userdata, msg):
    print(f"Topic: {msg.topic}")
    print(f"Payload: {msg.payload.decode('utf-8')}")


# Create MQTT client
client = mqtt.Client(
    mqtt.CallbackAPIVersion.VERSION2,
    client_id="python_subscriber"
)




print("MQTT data rx")

client.on_connect = on_connect
client.on_message = on_message

# Connect
client.connect(BROKER, PORT, 60)

# Continuously listen for messages
client.loop_forever()