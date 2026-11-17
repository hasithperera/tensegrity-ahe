#include <Arduino.h>


#include <SPI.h>
#include <WiFiNINA.h>
#include <WiFiUdp.h>
#include <PID_v1.h>

#include <ArduinoMqttClient.h>
#include <Arduino_LSM6DS3.h>

// put function declarations here:


#define stby 6
#define PWMA A2
#define PWMB 3

#define AIN1 A1
#define AIN2 A3
#define enc_A1 9
#define enc_A2 10

//check and fix - place holders for now
#define BIN1 5
#define BIN2 4
#define enc_B1 11
#define enc_B2 13

#define strut_id 0  // 0,1,2 - change before upload
// #define debug 1 

char ssid[] = "ahe";
char password[] = "Morgantown";
char print[40];

char mtr_state[7] ="------"; //global motor state

const unsigned int UDP_PORT = 52311;

//encorder counts

long enc_A_cnt = 500;
long enc_B_cnt = 500;

double Setpoint_a, Input_a, Output_a;
double Setpoint_b, Input_b, Output_b;

//Specify the links and initial tuning parameters
double Kp=.8,Ki=0, Kd=.02;
PID mypid_a(&Input_a, &Output_a, &Setpoint_a, Kp, Ki, Kd, DIRECT);
PID mypid_b(&Input_b, &Output_b, &Setpoint_b, Kp, Ki, Kd, DIRECT);

WiFiUDP udp;

WiFiClient wifiClient;
MqttClient mqttClient(wifiClient);

char packet[12];

const char broker[] = "192.168.1.9";
int port= 1883; 
char topic[30];  //location to store mqtt topic


void isr_a();
void isr_b();
void internal_PID_loop(int m0_len,int m1_len);
void mqtt_send();
void mqtt_alive();

// wired or wireless debugging

#define debug_fun Serial.print

//#define debug_l0 1 - very low level verification frequent prints
#define debug_l1 1  // intermidiate level 

// following should be disable only when every thing is working 
#define debug_lT 1  // test packet operation - one strut only respont to one motor at a time
// #define mqtt 1 


float read_acc_mag(){
  float x,y,z;
  IMU.readAcceleration(x, y, z);
  return sqrtf(x*x+y*y+z*z);
}


void eval_mqtt_send_speed(){

  float ts = millis();
  float ts_loop = millis();
  for(int i=0;i<5000;i++){
    strcpy(topic,"ahe/0/eval");
    sprintf(print,"%.2f",millis()-ts);
    mqtt_send();
    delay(50);
    Serial.println(i);
    if((millis()-ts_loop)>1000){
      mqtt_alive();
    }
  }
  Serial.println("# i eval done");
}

void loop_acc(){
  Serial.println("# i acc loop");
  for(int i=0;i<500;i++){
    strcpy(topic,"ahe/0/acc");
    sprintf(print,"%.2f",read_acc_mag());

    debug_fun(print);
    delay(100);
  }
}

void init_IMU(){
  if (!IMU.begin()) {
    Serial.println("# e IMU");
  }
  Serial.println("# i IMU ok");

}

void init_mqtt(){
  if (!mqttClient.connect(broker, port)) {
    Serial.print("# e=");
    Serial.println(mqttClient.connectError());
  }
  Serial.println("# i MQTT ok");
  sprintf(topic,"ahe/%d/i",strut_id);
  strcpy(print,"alive");
  mqtt_send();
}

void mqtt_alive(){
  mqttClient.poll();
}

void mqtt_send(){
  // use topic,print arrays to send data
    mqttClient.beginMessage(topic);
    mqttClient.print(print);
    mqttClient.endMessage();
}

void init_motors(){
  pinMode(stby,OUTPUT);
  pinMode(PWMA,OUTPUT);
  pinMode(AIN1,OUTPUT);
  pinMode(AIN2,OUTPUT);

  pinMode(PWMB,OUTPUT);
  pinMode(BIN1,OUTPUT);
  pinMode(BIN2,OUTPUT);

  digitalWrite(stby,HIGH);
  analogWrite(PWMA,128);
}

void set_motor(int motor,int dir,int speed){
  // set speed,direction for motor 0,1
  #ifdef debug
    sprintf(print,"set_mtr:%d,%d,%d",motor,dir,speed);
    Serial.println(print);
  #endif
  
  if (motor){
    //m1 cmds
    analogWrite(PWMB,speed);
    mtr_state[strut_id*2+1]='M';
    if(dir){
      digitalWrite(BIN1,HIGH);
      digitalWrite(BIN2,LOW);
      return;
    }
    digitalWrite(BIN1,LOW);
    digitalWrite(BIN2,HIGH);
    return;

  }else{
    //m0 cmds
    analogWrite(PWMA,speed);
    mtr_state[strut_id*2]='M';
    if(dir){
      digitalWrite(AIN1,HIGH);
      digitalWrite(AIN2,LOW);
      return;
    }
    digitalWrite(AIN1,LOW);
    digitalWrite(AIN2,HIGH);

  }
  
}

void motor_fwd(){
  digitalWrite(AIN1,HIGH);
  digitalWrite(AIN2,LOW);
}

void motor_rev(){
  digitalWrite(AIN1,LOW);
  digitalWrite(AIN2,HIGH);
}

void stop_motor(int motor){

  // Serial.print("# mtr stop ");
  // Serial.println(motor);  

  if(motor){
    //m1-b
    digitalWrite(BIN1,LOW);
    digitalWrite(BIN2,LOW);
    mtr_state[strut_id*2+1]='S';

  }else{
    //m0-a
    digitalWrite(AIN1,LOW);
    digitalWrite(AIN2,LOW);
    mtr_state[strut_id*2]='S';

  }

  // Serial.println(mtr_state);

}

void reset_enc_cnt(){
  enc_A_cnt = 0;
  enc_B_cnt = 0;
}

void init_encorders(){
  pinMode(enc_A1,INPUT);
  pinMode(enc_A2,INPUT);

  pinMode(enc_B1,INPUT);
  pinMode(enc_B2,INPUT);


  // need to replace with udp init packet
  enc_A_cnt = 0;
  enc_B_cnt = 0;

  attachInterrupt(enc_A1,isr_a,RISING);
  attachInterrupt(enc_B1,isr_b,RISING);
}

int init_wifi(){
  Serial.print("Connecting to WiFi");
  WiFi.begin(ssid);

  while (WiFi.status() != WL_CONNECTED) {
    delay(100);
    Serial.print(".");
  }
  Serial.print("IP address: ");
  Serial.println(WiFi.localIP());

  return 1;
}

int udp_listen(){
  if (udp.begin(UDP_PORT)) {
    Serial.print("UDP listening on port ");
    Serial.println(UDP_PORT);
    return 1;
  } else {
    Serial.println("Failed to start UDP listener!");
    return 0;
  }
}

void send_udp(){
    udp.beginPacket("192.168.1.255", 5000);
    // sprintf(packet,"%04d,%04d:",enc_A_cnt,enc_B_cnt);
    udp.write((uint8_t*)print, 22);
    udp.endPacket();
}



void update_mtr_state(){
  mtr_state[strut_id*2]='M';
  mtr_state[strut_id*2+1]='M';
}


int udp_strut_id;


int extract_udp_cmd(){
  
  sprintf(print,"\n# udp in:%s",packet);
  Serial.println(print);
  


  if(packet[9]=='H'){
    //halt packet
    Serial.println("# i Halt packet");
    return 1;
  }

 
  if(packet[9]=='T'){
    //halt packet
    Serial.println("# single motor move");
    Serial.print("M:");
    Serial.println(packet[8]);

    // return 2;
  }
  
  //startup packet
  if(packet[9]=='I'){
    //xxxxyzzzzI - document this space

    //init data
    #ifdef debug_l1
      sprintf(print,"# udp:%s\n",packet);
      Serial.print(print);
    #endif

    char tmp[5];
    long int a_tmp,b_tmp;
    int udp_strut_id;
    //
    memcpy(tmp,packet,4);
    sscanf(tmp,"%04d",a_tmp);

    udp_strut_id = packet[5]-'0';

    memcpy(tmp,packet+6,4);
    sscanf(tmp,"%04d",a_tmp);

    sprintf(print,"# %d - %d - %d ",a_tmp,udp_strut_id,b_tmp);
    Serial.println(print);
    
    return 2;
  }



  // use strct id and get motor length
  int mtr_a_len,mtr_b_len;
  mtr_a_len = int(packet[strut_id*2]);
  mtr_b_len = int(packet[strut_id*2+1]);

  update_mtr_state();
  internal_PID_loop(mtr_a_len,mtr_b_len);
  
  return 0;
}



void internal_PID_loop(int m0_len,int m1_len){

  // calculate counts for motors and direction
  long mtr_a_cnt = int(m0_len * 23.33);
  long mtr_b_cnt = int(m1_len * 23.33);

  sprintf(print,"\nPID a: s:%d,c:%d",mtr_a_cnt,enc_A_cnt);
  Serial.println(print);
  sprintf(print,"PID b: s:%d,c:%d",mtr_b_cnt,enc_B_cnt);
  Serial.println(print);


  Setpoint_a = 0;
  // Input_a = (mtr_a_cnt - enc_A_cnt)*1.0;
  // Input_b = (mtr_b_cnt - enc_B_cnt)*1.0;

  //pass through to the PID loop
  mtr_state[strut_id*2]=='M';
  mtr_state[strut_id*2+1]=='M';

  Serial.println(mtr_state);

  unsigned long pid_st = millis();
  while(mtr_state[strut_id*2]=='M' || mtr_state[strut_id*2+1]=='M'){

      //added halt cmd - testing
      
      #ifdef debug_l0
        Serial.print('.');
      #endif

      int packetSize = udp.parsePacket();
      if (packetSize) {
        udp.read(packet,10);
        sprintf(print,"\nudp PID[9]:%c %s\n",packet[9],packet);
        Serial.print(print);

        int cmd_id = extract_udp_cmd();

        if(cmd_id==1)
          break;
      }



      Input_a = abs(mtr_a_cnt - enc_A_cnt)*-1.0;
      Input_b = abs(mtr_b_cnt - enc_B_cnt)*-1.0;

      mypid_a.Compute();
      mypid_b.Compute();

      #ifdef mqtt
        strcpy(topic,"ahe/0/enca");
        sprintf(print,"%04d",enc_A_cnt);
        mqtt_send();

        strcpy(topic,"ahe/0/encb");
        sprintf(print,"%04d",enc_B_cnt);
        mqtt_send();
      #endif
      // sprintf(print,"%04d,%04d",enc_A_cnt,mtr_a_cnt);
      // Serial.println(print);
      
    // send_udp();

    #ifdef debug_lT
        if (packet[9]=='T'){
          // sprintf(print,"# lT mode");
          // Serial.println(print);
          
          if(packet[8]=='0'){
            if(abs(mtr_a_cnt - enc_A_cnt)>10){
              set_motor(0,mtr_a_cnt>enc_A_cnt,map(int(abs(Output_a)),int(10),int(255),int(30),int(255)));
            }else{
              break;
              // stop_motor(0);
              // stop_motor(1);
            }
          }
          if(packet[8]=='1'){
              if(abs(mtr_b_cnt - enc_B_cnt)>10){
                set_motor(1,mtr_b_cnt>enc_B_cnt,map(int(abs(Output_b)),int(10),int(255),int(30),int(255)));
              }else{
                // stop_motor(1);
                break;
              }
          }

        }else{

          if(abs(mtr_a_cnt - enc_A_cnt)>10 && mtr_state[strut_id*2]=='M'){
            set_motor(0,mtr_a_cnt>enc_A_cnt,map(int(abs(Output_a)),int(10),int(255),int(30),int(255)));
          }else{
            stop_motor(0);
          }

          if(abs(mtr_b_cnt - enc_B_cnt)>10 && mtr_state[strut_id*2+1]=='M'){
            set_motor(1,mtr_b_cnt>enc_B_cnt,map(int(abs(Output_b)),int(10),int(255),int(30),int(255)));
          }else{
            stop_motor(1);
          }
        }
      
      // remove to stop simultanious moves : respont to state set cmd
      // 16 Nov :  needs testing
  
      // if(abs(mtr_a_cnt - enc_A_cnt)>10 && mtr_state[strut_id*2]=='M'){
      //       set_motor(0,mtr_a_cnt>enc_A_cnt,map(int(abs(Output_a)),int(10),int(255),int(30),int(255)));
      //     }else{
      //       stop_motor(0);
      // }

      //     if(abs(mtr_b_cnt - enc_B_cnt)>10 && mtr_state[strut_id*2+1]=='M'){
      //       set_motor(1,mtr_b_cnt>enc_B_cnt,map(int(abs(Output_b)),int(10),int(255),int(30),int(255)));
      //     }else{
      //       stop_motor(1);
      //     }
    #endif

    
      
    delay(3);
    Serial.print('.');

    

  }

  // stop all motors on exit while
  stop_motor(1);
  stop_motor(0);

  #ifdef debug
    debug_fun(print);
  #endif
  
  // Serial.print("run time:");
  // Serial.println((millis()-pid_st));

  sprintf(print,"# end state a:%04d b:%04d",enc_A_cnt,enc_B_cnt);
  Serial.println(print);
  Serial.println(mtr_state);

}

long enc_a_old,enc_b_old=0;


void setup() {

  init_encorders();
  init_motors();
  Serial.begin(9600);
 

  while (!Serial && millis() < 5000);
  Serial.println("Tensegrity AHE - 1"); 

  init_wifi();
  udp_listen();


  mypid_a.SetMode(AUTOMATIC);
  mypid_b.SetMode(AUTOMATIC);


  #ifdef mqtt
    init_mqtt();  
  #endif
  // init_IMU();

  // eval_mqtt_send_speed();

}



void loop() {
  
  
 int packetSize = udp.parsePacket();
  if (packetSize) {
    udp.read(packet,10);

    #ifdef debug
      Serial.println(packet);
    #endif
    extract_udp_cmd();
  }

  //mqtt keep alive
  mqttClient.poll();


}

//ISR functions
 
void isr_a(){
  if(digitalRead(enc_A2))
    enc_A_cnt++;
  else
    enc_A_cnt--;

}

void isr_b(){
  if(digitalRead(enc_B2))
    enc_B_cnt++;
  else
    enc_B_cnt--;

}
