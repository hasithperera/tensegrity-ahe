#include <Arduino.h>


#include <SPI.h>
#include <WiFiNINA.h>
#include <WiFiUdp.h>
#include <PID_v1.h>

#include <ArduinoMqttClient.h>
#include <Arduino_LSM6DS3.h>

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

#define length_cal 26.5 

#define strut_id 0  // 0,1,2 - change before upload


char ssid[] = "ahe";
char password[] = "Morgantown";
char print[40];

char mtr_state[7] ="------"; //global motor state
char mtr_schedule_move[3];

const unsigned int UDP_PORT = 52311;

//encorder counts

long enc_A_cnt = 500;
long enc_B_cnt = 500;

double Setpoint_a, Input_a, Output_a;
double Setpoint_b, Input_b, Output_b;

//Specify the links and initial tuning parameters
double Kp=0.8,Ki=0, Kd=.01;
PID mypid_a(&Input_a, &Output_a, &Setpoint_a, Kp, Ki, Kd, DIRECT);
PID mypid_b(&Input_b, &Output_b, &Setpoint_b, Kp, Ki, Kd, DIRECT);

WiFiUDP udp;

WiFiClient wifiClient;
MqttClient mqttClient(wifiClient);

char packet[12];

const char broker[] = "192.168.0.100";
int port= 1883; 
char topic[30];  //location to store mqtt topic

int udp_strut_id;
long int loop_ti;
float x,y,z;

// put function declarations here:

void isr_a();
void isr_b();
void internal_PID_loop(int m0_len,int m1_len);
void mqtt_send();
void mqtt_alive();
void init_mqtt();

// wired or wireless debugging

#define debug_fun Serial.print

//#define debug_l0 1 - very low level verification frequent prints
#define debug_l1 1  // intermidiate level 

// following should be disable only when every thing is working 
// #define debug_lT 1  // test packet operation - one strut only respont to one motor at a time
// #define mqtt 1 
// #define debug_mqtt 1 //MQTT PID data sending
#define min_speed 60

float read_acc_mag(){
 
  IMU.readAcceleration(x, y, z);
  return sqrtf(x*x+y*y+z*z);
}

void data_response(){
  // 

  init_mqtt();
  for(int i =0;i<20;i++){
    read_acc_mag();
    sprintf(print,"%ld,%.2f,%.2f,%.2f",millis(),x,y,z);

    sprintf(topic,"ahe/%d/acc",strut_id);
    mqtt_send();
    delay(20);
  }

  // send encoder counts

  sprintf(topic,"ahe/state");
  sprintf(print,"%d,%04ld,%04ld",strut_id,enc_A_cnt,enc_B_cnt);
  mqtt_send();

}

void vibe_test(){
  unsigned long st = millis();
  while(millis()-st<30000){
    read_acc_mag();
    sprintf(print,"%ld,%.2f,%.2f,%.2f",millis(),x,y,z);

    sprintf(topic,"ahe/%d/acc",strut_id);
    mqtt_send();
  }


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

  // mqttClient.setConnectionTimeout(5000);
  mqttClient.setKeepAliveInterval(1000000);
  mqttClient.setTimeout(100000);

  if (!mqttClient.connect(broker, port)) {
    Serial.print("# e=");
    Serial.println(mqttClient.connectError());
  }

  Serial.println("# i MQTT ok");
  sprintf(topic,"ahe/info");
  sprintf(print,"%d",strut_id*100);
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

void init_encorder_cnt(int mtr,long int cnt){

  if(mtr){
    // mtr b
    enc_B_cnt = cnt;

  }else{
    //mtr a
    enc_A_cnt = cnt;
  }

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

int extract_udp_cmd(){
  
  sprintf(print,"\n# udp in:%s",packet);
  Serial.println(print);
  
  if(packet[9]=='R'){
    if(packet[8]-'0'==strut_id or packet[8]=='A' ){
      //  if (!mqttClient.connect(broker, port)) {

      //  }
      init_mqtt();

      // vibe test mode 
      if (packet[7]=='V'){
        vibe_test();
      }
      // got a data request
      data_response();
      return 5;
    }

  }

  if(packet[9]=='H'){
    //halt packet
    sprintf(print,"# i Halt packet,S:%c M:%c",packet[7],packet[8]);
    Serial.println(print);
    if ((packet[7]-'0')!=strut_id){
      return 1;
    }
  }

  //test motor move packet
  if(packet[9]=='T'){

    Serial.println("# single motor move");
    Serial.print("S:");
    Serial.print(packet[7]);
    Serial.print("M:");
    Serial.print(packet[8]);
    

    //check for strut id
    if ((packet[7]-'0')!=strut_id){
      return 4;
    }

  }
  
  //startup packet
  if(packet[9]=='I'){
    //aaaaAsBBmI - v2 packet

    //init data
    #ifdef debug_l1
      sprintf(print,"# udp:%s\n",packet);
      Serial.print(print);
    #endif

    long int udp_init_cnt;
    int udp_motor_id,udp_strut_id;

    //
  
    sscanf(packet,"%ldA%dBB%dI",&udp_init_cnt,&udp_strut_id,&udp_motor_id);

    sprintf(print,"# udp decoded cmd: S%d-M%d set:%ld",udp_strut_id,udp_motor_id,udp_init_cnt);
    

    if (strut_id==udp_strut_id){
      Serial.println(print);
      init_encorder_cnt(udp_motor_id,udp_init_cnt);
    }else{
      Serial.println("# CMD not for me !");
    }
    
    return 2;
  }

  //v2 simultaneous mode
  if(packet[9]=='O'){
    if (packet[8] && 1<<strut_id){
      return 1;
    }
  }

  //schedule move
  if(packet[9]=='S'){
    if(packet[8] && 1<<strut_id){
      mtr_schedule_move[0] = packet[strut_id*2];
      mtr_schedule_move[1] = packet[strut_id*2];
      mtr_schedule_move[2] = 'L';

      sprintf(topic,"ahe/%d/info",strut_id);
      sprintf(print,"move loaded: %s",mtr_schedule_move);
      mqtt_send();
    }

  }

  int mtr_a_len,mtr_b_len;
  mtr_a_len = int(packet[strut_id*2]);
  mtr_b_len = int(packet[strut_id*2+1]);

  //run schedule move
  if(packet[9]=='L'){
    


    if(packet[8] && 1<<strut_id){
      if(mtr_schedule_move[2]!='L'){
      // error handel, no scheduled move
        sprintf(topic,"ahe/%d/info",strut_id);
        sprintf(print,"no move loaded");
        mqtt_send();

      }
      mtr_a_len = mtr_schedule_move[0];
      mtr_b_len = mtr_schedule_move[1];
    }

    sprintf(topic,"ahe/%d/info",strut_id);
    sprintf(print,"exec loaded move");
    mqtt_send();

  }

  // use strct id and get motor length


  update_mtr_state();

  #ifdef debug_mqtt
    if (!mqttClient.connect(broker, port)){
      Serial.println("# mqtt error");
    }
  #endif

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

    if (packet[9]=='T'){

      if(packet[8]=='0'){
        if(abs(mtr_a_cnt - enc_A_cnt)>10){
          set_motor(0,mtr_a_cnt>enc_A_cnt,map(int(abs(Output_a)),10,255,min_speed,255));
        }else{
         break;
             
      }
    }
    if(packet[8]=='1'){
      if(abs(mtr_b_cnt - enc_B_cnt)>10){
        set_motor(1,mtr_b_cnt>enc_B_cnt,map(int(abs(Output_b)),10,255,min_speed,255));
      }else{
        break;
      }
    }

    }else{

    if(abs(mtr_a_cnt - enc_A_cnt)>10 && mtr_state[strut_id*2]=='M'){
      set_motor(0,mtr_a_cnt>enc_A_cnt,map(int(abs(Output_a)),10,255,min_speed,255));
    }else{
      stop_motor(0);
    }

    if(abs(mtr_b_cnt - enc_B_cnt)>10 && mtr_state[strut_id*2+1]=='M'){
      set_motor(1,mtr_b_cnt>enc_B_cnt,map(int(abs(Output_b)),10,255,min_speed,255));
    }else{
      stop_motor(1);
    }
    }

  }
      
  delay(3);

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


void test_motor_speed_lim(int mtr_id,int dir){

reset_enc_cnt();
long int base_cnt = 0;

for (int i=0;i+=10;i<254){


  //move down
  set_motor(mtr_id,dir,i);

  Serial.print("Speed:");
  Serial.println(i);
  int packetSize = udp.parsePacket();
  if (packetSize) {
    udp.read(packet,10);
    if(extract_udp_cmd()==1){
      stop_motor(mtr_id);
      break;
    }
  
  }
  delay(2000);
  Serial.print("enc:");
  Serial.println(enc_B_cnt);
  
}

}


void setup() {

  init_encorders();
  init_motors();
  Serial.begin(9600);
 

  while (!Serial && millis() < 5000);
  Serial.println("Tensegrity AHE - v1"); 
  Serial.print("Strut ID:");
  Serial.println(strut_id);

  init_wifi();
  udp_listen();


  mypid_a.SetMode(AUTOMATIC);
  mypid_b.SetMode(AUTOMATIC);



  init_mqtt();  
  init_IMU();
  // eval_mqtt_send_speed();
  loop_ti = millis();

  //test_motor_speed_lim(1,0);
}

void loop() {
  
   
  int packetSize = udp.parsePacket();
  if (packetSize) {
    udp.read(packet,10);
    extract_udp_cmd();
  }

  // Serial.print('.');
  
  if ((millis()-loop_ti) > 50){
    mqttClient.poll();
    loop_ti = millis();
  }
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
