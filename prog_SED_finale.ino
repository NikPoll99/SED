#include <Ultrasonic.h>
#include "BluetoothSerial.h"
#include <EasyBuzzer.h>

#if !defined(CONFIG_BT_ENABLED) || !defined(CONFIG_BLUEDROID_ENABLED)
#error Bluetooth is not enabled! Please run `make menuconfig` to and enable it
#endif

#define PIN_GLED1 17
#define PIN_GLED2 16
#define PIN_YLED 4
#define PIN_RLED 2
#define PIN_BUZZER 13

#define PIN_P1 33
#define PIN_P2 25
#define PIN_RESET 26
#define PIN_BTNSEND 14
#define PIN_BTNPSW 27

#define NUMBER_OF_STATES 8

#define MAX_PASSWORD_LENGTH 10
#include "sed_config.h"

Ultrasonic ultrasonic(22, 23);
BluetoothSerial SerialBT;


/*INPUTS*/
int P1,P2,RIL,RESET,BTNSEND;

typedef struct transition{
  bool (*cond_func)();
  void (*state_func)();
  int destination_status;
} Transition;

/* STATE */
int curr_state;

Transition ***transitions_arr;
int *transition_size_arr;

Transition *generate_transition(bool (*cond_func)(), void (*state_func)(), int destination){
  Transition *trn = (Transition*)malloc(sizeof(Transition));
  trn->cond_func = cond_func;
  trn->state_func = state_func;
  trn->destination_status = destination;
  return trn;
}
Transition **generate_state(int transitions_count){
    return (Transition**)malloc(sizeof(Transition*) * transitions_count);
}
Transition ***generate_transitions_arr(int status_length){
    return (Transition***)malloc(sizeof(Transition**) * status_length);
}



/*Variabili di utilità*/
int hcsr04_can_listen,MAX_LEN_PASSWORD_REACHED;

//psw variables
int password_mode,BTNPSW,BTNPSW_OLD;
long int pswbtn_start_time;
int psw_array[MAX_PASSWORD_LENGTH];
int psw_times_count;

/* LAMPEGGIO */
int cycles_count = 0;
int RLed_global;
int Buzzer_global;

void fs1();
void fs2();
void fs3();
void fs4();
void fs5();
void fs6();
void fs7();
void fs8();

bool can01();
bool can07();
bool can12();
bool can17();
bool can28();
bool can24();
bool can27();
bool can34();
bool can35();
bool can37();
bool can40();
bool can47();
bool can56();
bool can57();
bool can60();
bool can70();

long int time_diff(long int from);
int psw_codificator(long int mils);

void set_output(int GLed1, int GLed2, int YLed, int RLed, int bzzr, int hcsr04_listen){
  digitalWrite(PIN_GLED1, GLed1);
  digitalWrite(PIN_GLED2, GLed2);
  digitalWrite(PIN_YLED, YLed);
  
  hcsr04_can_listen = hcsr04_listen;
  RLed_global = RLed;
  Buzzer_global = bzzr;
  /*
  digitalWrite(PIN_RLED, RLed);
  if(bzzr == 1) {
    EasyBuzzer.beep(100);
  } else {
    EasyBuzzer.beep(0);
  }*/
}

void fs0(){
  Serial.println("Entrato nello stato 0");
  //RESET VARIABILI
  hcsr04_can_listen = 0;
  MAX_LEN_PASSWORD_REACHED = 0;
  password_mode = 0;
  curr_state = 0;
  BTNPSW_OLD = 0;
  BTNPSW = 0;
  psw_times_count = 0;
  //Inizializzo psw_array
  for(int i = 0; i < MAX_PASSWORD_LENGTH; i++){
    psw_array[i] = -1;
  }
  set_output(1,0,0,0,0,1);
}
void fs1(){
  Serial.println("Entrato nello stato 1");
  set_output(1,0,0,0,0,1);
}
void fs2(){
  Serial.println("Entrato nello stato 2");
  set_output(0,0,1,0,0,1);
  password_mode = 1;
}
void fs8(){
  Serial.println("Entrato nello stato 8");
  set_output(0,0,1,0,0,1);
  password_mode = 0;

  int ok = 1;
  //Check password
  for(int i = 0; i < MAX_PASSWORD_LENGTH; i++){
    if(psw_array[i] != my_password[i]){
      ok = 0;
      break;
    }
  }
  if(ok == 1){
    fs3();//Corretta --> passa a stato 3
    curr_state = 3;
  }
  else{
    fs7();//Altrimenti stato di errore.
    curr_state = 7;
  }
}

void fs3(){
  Serial.println("Entrato nello stato 3");
  set_output(1,1,0,0,0,1);
}
void fs4(){
  Serial.println("Entrato nello stato 4");
  set_output(1,0,0,0,0,1);
}
void fs5(){
  Serial.println("Entrato nello stato 5");
  set_output(0,1,0,0,0,1);
}
void fs6(){
  Serial.println("Entrato nello stato 6");
  set_output(0,0,0,0,0,0);
}
void fs7(){
  Serial.println("Entrato nello stato 7");
  set_output(0,0,0,1,1,0);
  SerialBT.println("ATTENZIONE: Rilevata una presenza!");
}


void setup(){
  Serial.begin(9600);
  //Pin setup
  EasyBuzzer.setPin(PIN_BUZZER);
  SerialBT.begin("ESP32SED"); //Bluetooth device name

  pinMode(PIN_GLED1, OUTPUT);
  pinMode(PIN_GLED2, OUTPUT);
  pinMode(PIN_YLED, OUTPUT);
  pinMode(PIN_RLED, OUTPUT);

  pinMode(PIN_P1, INPUT);
  pinMode(PIN_P2, INPUT);
  pinMode(PIN_RESET, INPUT);
  pinMode(PIN_BTNSEND, INPUT);
  pinMode(PIN_BTNPSW, INPUT);

  //setup transizioni e stati
  transitions_arr = generate_transitions_arr(NUMBER_OF_STATES);
  transition_size_arr = (int*)malloc(sizeof(int)*NUMBER_OF_STATES);

  transitions_arr[0] = generate_state(2);
  transitions_arr[0][0] = generate_transition(&can01, &fs1, 1);
  transitions_arr[0][1] = generate_transition(&can07, &fs7, 7);
  transition_size_arr[0] = 2;

  transitions_arr[1] = generate_state(2);
  transitions_arr[1][0] = generate_transition(&can12, &fs2, 2);
  transitions_arr[1][1] = generate_transition(&can17, &fs7, 7);
  transition_size_arr[1] = 2;

  transitions_arr[2] = generate_state(3);
  transitions_arr[2][0] = generate_transition(&can28, &fs8, 8);
  transitions_arr[2][1] = generate_transition(&can24, &fs4, 4);
  transitions_arr[2][2] = generate_transition(&can27, &fs7, 7);
  transition_size_arr[2] = 3;

  transitions_arr[3] = generate_state(3);
  transitions_arr[3][0] = generate_transition(&can34, &fs4, 4);
  transitions_arr[3][1] = generate_transition(&can35, &fs5, 5);
  transitions_arr[3][2] = generate_transition(&can37, &fs7, 7);
  transition_size_arr[3] = 3;

  transitions_arr[4] = generate_state(2);
  transitions_arr[4][0] = generate_transition(&can40, &fs0, 0);
  transitions_arr[4][1] = generate_transition(&can47, &fs7, 7);
  transition_size_arr[4] = 2;

  transitions_arr[5] = generate_state(2);
  transitions_arr[5][0] = generate_transition(&can56, &fs6, 6);
  transitions_arr[5][1] = generate_transition(&can57, &fs7, 7);
  transition_size_arr[5] = 2;

  transitions_arr[6] = generate_state(1);
  transitions_arr[6][0] = generate_transition(&can60, &fs0, 0);
  transition_size_arr[6] = 1;

  transitions_arr[7] = generate_state(1);
  transitions_arr[7][0] = generate_transition(&can70, &fs0, 0);
  transition_size_arr[7] = 1;

  fs0();
}



bool can01(){
  return (P1 == 1) && !can07();
}
bool can07(){
  return ((P2 == 1) || (RIL == 1));
}
bool can12(){
  return (P1 == 0) && !can17();
}
bool can17(){
  return ((P2 == 1) || (RIL == 1));
}
bool can28(){
  return BTNSEND == 1 && !can24();
}
bool can24(){
  return P1==1 && !can27();
}
bool can27(){
  return ((RIL == 1) || (P2 == 1) || (MAX_LEN_PASSWORD_REACHED == 1));
}
bool can34(){
  return P1 == 1 && !can35();
}
bool can35(){
  return P2 == 1 && !can37();
}
bool can37(){
  return RIL == 1;
}
bool can40(){
  return P1 == 0 && !can47();
}
bool can47(){
  return (P2 == 1) || (RIL == 1);
}
bool can56(){
  return P2 == 0 && !can57();
}
bool can57(){
  return (P1 == 1) || (RIL == 1);
}
bool can60(){
  return (P1 == 0) && (P2 == 0) && (RESET == 1);
}
bool can70(){
  return (P1 == 0) && (P2 == 0) && (RESET == 1);
}

void read_inputs(){
  if(password_mode == 1){
    BTNPSW = digitalRead(PIN_BTNPSW);
    if(BTNPSW == 0 && BTNPSW_OLD == 1){
      Serial.println("Rilasciato il bottone");
      long int diff = time_diff(pswbtn_start_time);
      int temp_psw = psw_codificator(diff);
      psw_array[psw_times_count++] = temp_psw;
      BTNPSW_OLD = 0;
    }else if(BTNPSW == 1 && BTNPSW_OLD == 0){
      Serial.println("Pressato il bottone");
      if(psw_times_count == MAX_PASSWORD_LENGTH){
        MAX_LEN_PASSWORD_REACHED = 1;
        //Va in errore
      }
      //On button pressed
      pswbtn_start_time = millis();
      BTNPSW_OLD = 1;
    }
  }
  P1 = digitalRead(PIN_P1);
  P2 = digitalRead(PIN_P2);
  int distance = ultrasonic.read();
  
  if(hcsr04_can_listen==1){
    if(distance < 20){
      RIL=1;
    }else {
      RIL=0;
    }
      
  }
  RESET = digitalRead(PIN_RESET);
  BTNSEND = digitalRead(PIN_BTNSEND);
}

bool on_or_off = true;
void loop(){
  //Codice per lampeggio
  //Lampeggio ogni 5 cicli di entrambi
  if(cycles_count++ == 5){
    //Appena arriva a 50 cicli resetto gli stessi e nego l'on_off precedente
    on_or_off = !on_or_off;
    cycles_count = 0;
  }
  if(RLed_global == HIGH && on_or_off){
    digitalWrite(PIN_RLED, HIGH);
  }else{
    digitalWrite(PIN_RLED, LOW);
  }
  if(Buzzer_global == 1 && on_or_off) {
    EasyBuzzer.beep(100);
  } else {
    EasyBuzzer.beep(0);
  }
  //----
  delay(100);
  EasyBuzzer.update();
  read_inputs();
  int possible_transitions = transition_size_arr[curr_state];
  Transition **curr_transitions_arr = transitions_arr[curr_state];
  for(int i = 0; i < possible_transitions; i++){
    Transition *t = curr_transitions_arr[i];
    if(t->cond_func()){
      curr_state = t->destination_status;
      t->state_func();
      break;
    }
  }
}


int psw_codificator(long int mils){
  Serial.println(mils);
  if(mils < 1000) return 1;
  else if(mils < 3000) return 2;
  return 3;
}


long int time_diff(long int from){
  long int diff = millis() - from;
  return (diff>=0)?diff:(-diff);
}
