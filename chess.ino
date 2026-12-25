//ArduinoMega Chess 1.0 M5Stack
//engine 1.4 
//Sergey Urusov, ususovsv@gmail.com

#include <M5Stack.h> 
//#include <M5StackUpdater.h>
#include <Preferences.h>

Preferences prefs;

//Retro-ESP32 d-pad, same pins and thresholds as components/retro-go/targets/retro-esp32.h
#define DPAD_X_PIN 34 //ADC1_CHANNEL_6
#define DPAD_Y_PIN 35 //ADC1_CHANNEL_7
#define DPAD_UP    2052
#define DPAD_DOWN  1400
#define DPAD_LEFT  2068
#define DPAD_RIGHT 1400
enum { DNONE, DUP, DDOWN, DLEFT, DRIGHT };

uint16_t CBLACK,CBLUE,CRED,CGREEN,CCYAN,CMAGENTA,CYELLOW,CWHITE,CGRAY,CDARK,CGRAY2,CBLACKF,CWHITEF,CWHITEFIG,CBLACKFIG,CBLACKCONT;

int cycle=0; // 
const signed char fp=1;
const signed char fn=2;
const signed char fb=3;
const signed char fr=4;
const signed char fq=5;
const signed char fk=6;
const int fig_weight[]={0,100,320,330,500,900,0};
const char fig_symb[]="  NBRQK";
unsigned long count;
boolean rotate=false;
const signed char polezero[8][8] PROGMEM={
             {  0,  0,  0,  0,  0,  0,  0,  0},
             {  0,  0,  0,  0,  0,  0,  0,  0},
             {  0,  0,  0,  0,  0,  0,  0,  0},
             {  0,  0,  0,  0,  0,  0,  0,  0},
             {  0,  0,  0,  0,  0,  0,  0,  0},
             {  0,  0,  0,  0,  0,  0,  0,  0},
             {  0,  0,  0,  0,  0,  0,  0,  0},
             {  0,  0,  0,  0,  0,  0,  0,  0},
             };  
const signed char polestart[8][8] PROGMEM={
             {-fr,-fn,-fb,-fq,-fk,-fb,-fn,-fr},
             {-fp,-fp,-fp,-fp,-fp,-fp,-fp,-fp},
             {  0,  0,  0,  0,  0,  0,  0,  0},
             {  0,  0,  0,  0,  0,  0,  0,  0},
             {  0,  0,  0,  0,  0,  0,  0,  0},
             {  0,  0,  0,  0,  0,  0,  0,  0},
             { fp, fp, fp, fp, fp, fp, fp, fp},
             { fr, fn, fb, fq, fk, fb, fn, fr},
             };  
             
signed char pole[8][8]={ //  3 
             {-fr,-fn,-fb,-fq,-fk,-fb,-fn,-fr},
             {-fp,-fp,-fp,-fp,-fp,-fp,-fp,-fp},
             {  0,  0,  0,  0,  0,  0,  0,  0},
             {  0,  0,  0,  0,  0,  0,  0,  0},
             {  0,  0,  0,  0,  0,  0,  0,  0},
             {  0,  0,  0,  0,  0,  0,  0,  0},
             { fp, fp, fp, fp, fp, fp, fp, fp},
             { fr, fn, fb, fq, fk, fb, fn, fr},
             };  
             
signed char pole0[8][8];  //   
signed char poledisp[8][8]; // 
signed char polechoice[7]; // 
boolean w00,w000,b00,b000;             
signed char blinkstep;
typedef struct {
  signed char fig1, fig2; //    
  signed char x1,y1,x2,y2; //     
  signed char check; //  
  signed char type; //  1-  ,2- ,3- ,4-5-6-7-  ,,,
  int weight; // , 
} step_type;
const int MAXSTEPS=1000; //.      
//!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
int MINDEPTH; //.   
int MAXDEPTH; //.   
int LIMDEPTH; //.       
const signed char MAXCUTS=10; //.. -  - (10-  ,  20)
boolean TRACE=0;
boolean solving=false;
boolean choice=false;
boolean sound=1;
short cur_step=1; //  , 1....
short limit=0; //  , 0-2;
//!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
const long limits[3]={4,15,60};
//                     0  1  2
step_type steps[MAXSTEPS]; //  
step_type cuts[MAXCUTS]; //  -
step_type lastbest;
int lastscore;
int minbeta,maxalpha;
int startweight;
int cur_level; //   ()
int start_var; //   , 1....
int cur_var; //  , 1....
int cur_choice; //   
boolean check_on_table; //  
boolean isstatus;
signed char WKJ=0,WKI=0,BKJ=0,BKI=0; // 
boolean endspiel=false; // 
signed char progress; //   0-100
boolean only_action=false; // -  
unsigned long starttime,endtime,limittime,quitime=0;             
int menu=0; // 
unsigned long lastpressedany;
int cursor_i=-1,cursor_j=0; //d-pad cursor column and row, -1 - not placed yet
int sel_i=-1,sel_j=0; //selected piece, -1 - none
boolean moveshown=false; //the opponent's last move is still framed
int promotion=0; //move type being chosen for a promotion (4-7), 0 - none
boolean submenu=0;
boolean movesload=0;
boolean isbeta=1;
boolean hidden=false;

const unsigned char fig[6][72] PROGMEM={
{0x0, 0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x7E, 0x0,  0x0,  0xFF, 0x0,
0x0,  0xFF, 0x0,  0x0,  0xFF, 0x0,  0x0,  0x7E, 0x0,  0x0,  0x3C, 0x0,  0x1,  0xFF, 0x80, 0x1,  0xFF, 0x80,
0x0,  0x3C, 0x0,  0x0,  0x3C, 0x0,  0x0,  0x7E, 0x0,  0x0,  0x7E, 0x0,  0x0,  0xFF, 0x0,  0x1,  0xFF, 0x80,
0x3,  0xFF, 0xC0, 0x7,  0xFF, 0xE0, 0x7,  0xFF, 0xE0, 0x7,  0xFF, 0xE0, 0x0,  0x0,  0x0,  0x0,  0x0,  0x0
}, //
{0x0, 0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x66, 0x0,  0x0,  0xFF, 0x0,  0x1,  0xFF, 0x80, 0x3,  0xFF, 0xC0,
0x7,  0xFF, 0xE0, 0xF,  0xFF, 0xF0, 0x1F, 0xFF, 0xF8, 0x1F, 0x3F, 0xF8, 0x1E, 0x3F, 0xF8, 0xC,  0x7F, 0xF8,
0x0,  0xFF, 0xF0, 0x1,  0xFF, 0xE0, 0x1,  0xFF, 0xC0, 0x1,  0xFF, 0x80, 0x1,  0xFF, 0x0,  0x0,  0xFE, 0x0,
0x0,  0x7E, 0x0,  0x7,  0xFF, 0xE0, 0xF,  0xFF, 0xF0, 0xF,  0xFF, 0xF0, 0x0,  0x0,  0x0,  0x0,  0x0,  0x0
},  //
{0x0, 0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x3C, 0x0,  0x0,  0x7E, 0x0,  0x0,  0x7E, 0x0,  0x0,  0x3C, 0x0,
0x1,  0xFF, 0x80, 0x3,  0xFF, 0xC0, 0x7,  0xFF, 0xE0, 0x7,  0xFF, 0xE0, 0x7,  0xFF, 0xE0, 0x7,  0xFF, 0xE0,
0x7,  0xFF, 0xE0, 0x7,  0xFF, 0xE0, 0x7,  0xFF, 0xE0, 0x3,  0xFF, 0xC0, 0x1,  0xFF, 0x80, 0x0,  0xFF, 0x0,
0x8,  0x7E, 0x10, 0x1C, 0x7E, 0x38, 0x3F, 0xFF, 0xFC, 0x3F, 0xFF, 0xFC, 0x0,  0x0,  0x0,  0x0,  0x0,  0x0
}, // 
{0x0, 0x0,  0x0,  0x0,  0x0,  0x0,  0xF,  0x3C, 0xF0, 0xF,  0x3C, 0xF0, 0xF,  0xFF, 0xF0, 0xF,  0xFF, 0xF0,
0x7,  0xFF, 0xE0, 0x3,  0xFF, 0xC0, 0x3,  0xFF, 0xC0, 0x3,  0xFF, 0xC0, 0x3,  0xFF, 0xC0, 0x3,  0xFF, 0xC0,
0x3,  0xFF, 0xC0, 0x3,  0xFF, 0xC0, 0x3,  0xFF, 0xC0, 0x3,  0xFF, 0xC0, 0x3,  0xFF, 0xC0, 0x3,  0xFF, 0xC0,
0x3,  0xFF, 0xC0, 0x7,  0xFF, 0xE0, 0xF,  0xFF, 0xF0, 0xF,  0xFF, 0xF0, 0x0,  0x0,  0x0,  0x0,  0x0,  0x0
}, //
{0x0, 0x0,  0x0,  0x0,  0x18, 0x0,  0x3,  0x3C, 0xC0, 0x7,  0x99, 0xE0, 0x33, 0x18, 0xCC, 0x7B, 0x18, 0xDE,
0x33, 0x18, 0xCC, 0x33, 0x18, 0xCC, 0x33, 0x18, 0xCC, 0x33, 0x18, 0xCC, 0x33, 0x18, 0xCC, 0x33, 0xBD, 0xCC,
0x1B, 0xBD, 0xD8, 0x1F, 0xFF, 0xF8, 0x1F, 0xFF, 0xF8, 0xF,  0xFF, 0xF0, 0xF,  0xFF, 0xF0, 0x7,  0xFF, 0xE0,
0x3,  0xFF, 0xC0, 0x7,  0xFF, 0xE0, 0xF,  0xFF, 0xF0, 0xF,  0xFF, 0xF0, 0x0,  0x0,  0x0,  0x0,  0x0,  0x0
}, //
{0x0, 0x0,  0x0,  0x0,  0x3C, 0x0,  0x0,  0x3C, 0x0,  0x0,  0x3C, 0x0,  0xF,  0x3C, 0xF0, 0x1F, 0xFF, 0xF8,
0x3F, 0xFF, 0xFC, 0x7F, 0xFF, 0xFE, 0x7F, 0xFF, 0xFE, 0x7F, 0xFF, 0xFE, 0x7F, 0xFF, 0xFE, 0x7F, 0xFF, 0xFE,
0x7F, 0xFF, 0xFE, 0x7F, 0xFF, 0xFE, 0x3F, 0xFF, 0xFC, 0x1F, 0xFF, 0xF8, 0xF,  0xFF, 0xF0, 0x7,  0xFF, 0xE0,
0x3,  0xFF, 0xC0, 0x7,  0xFF, 0xE0, 0xF,  0xFF, 0xF0, 0xF,  0xFF, 0xF0, 0x0,  0x0,  0x0,  0x0,  0x0,  0x0
}  //
};
const unsigned char fig_cont[6][72] PROGMEM={
{0x0, 0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x7E, 0x0,  0x0,  0x81, 0x0,  0x1,  0x0,  0x80,
0x1,  0x0,  0x80, 0x1,  0x0,  0x80, 0x0,  0x81, 0x0,  0x3,  0xC3, 0xC0, 0x2,  0x0,  0x40, 0x2,  0x0,  0x40,
0x3,  0xC3, 0xC0, 0x0,  0x42, 0x0,  0x0,  0x81, 0x0,  0x0,  0x81, 0x0,  0x1,  0x0,  0x80, 0x2,  0x0,  0x40,
0x4,  0x0,  0x20, 0x8,  0x0,  0x10, 0x8,  0x0,  0x10, 0x8,  0x0,  0x10, 0xF,  0xFF, 0xF0, 0x0,  0x0,  0x0
}, //
{0x0, 0x0,  0x0,  0x0,  0x66, 0x0,  0x0,  0x99, 0x0,  0x1,  0x0,  0x80, 0x2,  0xC0, 0x40, 0x4,  0xC0, 0x20,
0x8,  0x0,  0x10, 0x10, 0x0,  0x8,  0x20, 0x0,  0x4,  0x20, 0xC0, 0x4,  0x21, 0x40, 0x4,  0x12, 0x80, 0x4,
0xD,  0x0,  0x8,  0x2,  0x0,  0x10, 0x2,  0x0,  0x20, 0x2,  0x0,  0x40, 0x2,  0x0,  0x80, 0x1,  0x1,  0x0,
0x7,  0x81, 0xE0, 0x8,  0x0,  0x10, 0x10, 0x0,  0x8,  0x10, 0x0,  0x8,  0x1F, 0xFF, 0xF8, 0x0,  0x0,  0x0
},  //
{0x0, 0x0,  0x0,  0x0,  0x3C, 0x0,  0x0,  0x42, 0x0,  0x0,  0x81, 0x0,  0x0,  0x81, 0x0,  0x1,  0xC3, 0x80,
0x2,  0x18, 0x40, 0x4,  0x18, 0x20, 0x8,  0x18, 0x10, 0x8,  0x18, 0x10, 0x9,  0xFF, 0x90, 0x9,  0xFF, 0x90,
0x8,  0x18, 0x10, 0x8,  0x18, 0x10, 0x8,  0x18, 0x10, 0x4,  0x18, 0x20, 0x2,  0x18, 0x40, 0x9,  0x0,  0x90,
0x14, 0x81, 0x28, 0x23, 0x81, 0xC4, 0x40, 0x0,  0x2,  0x40, 0x0,  0x2,  0x7F, 0xFF, 0xFE, 0x0,  0x0,  0x0
}, // 
{0x0, 0x0,  0x0,  0x1F, 0x3C, 0xF8, 0x10, 0xC3, 0x8,  0x10, 0xC3, 0x8,  0x10, 0x0,  0x8,  0x10, 0x0,  0x8,
0xB,  0xFF, 0xD0, 0x4,  0x0,  0x20, 0x4,  0x0,  0x20, 0x4,  0x0,  0x20, 0x4,  0x0,  0x20, 0x4,  0x0,  0x20,
0x4,  0x0,  0x20, 0x4,  0x0,  0x20, 0x4,  0x0,  0x20, 0x4,  0x0,  0x20, 0x4,  0x0,  0x20, 0x4,  0x0,  0x20,
0x4,  0x0,  0x20, 0xB,  0xFF, 0xD0, 0x10, 0x0,  0x8,  0x10, 0x0,  0x8,  0x1F, 0xFF, 0xF8, 0x0,  0x0,  0x0
}, //
{0x0, 0x18, 0x0,  0x3,  0x24, 0xC0, 0x4,  0xC3, 0x20, 0x38, 0x66, 0x1C, 0x4C, 0xA5, 0x32, 0x84, 0xA5, 0x21,
0x4C, 0xA5, 0x32, 0x4C, 0xA5, 0x32, 0x4C, 0xA5, 0x32, 0x4C, 0xA5, 0x32, 0x4C, 0xA5, 0x32, 0x4C, 0x42, 0x32,
0x24, 0x42, 0x24, 0x20, 0x0,  0x4,  0x20, 0x0,  0x4,  0x10, 0x0,  0x8,  0x10, 0x0,  0x8,  0x8,  0x0,  0x10,
0x4,  0x0,  0x20, 0xF,  0xFF, 0xF0, 0x10, 0x0,  0x8,  0x10, 0x0,  0x8,  0x1F, 0xFF, 0xF8, 0x0,  0x0,  0x0
}, //
{0x0, 0x7E, 0x0,  0x0,  0x42, 0x0,  0x0,  0x42, 0x0,  0xF,  0xC3, 0xF0, 0x10, 0xC3, 0x8,  0x20, 0x7E, 0x4,
0x40, 0x3C, 0x2,  0x80, 0x18, 0x1,  0x80, 0x18, 0x1,  0x80, 0x18, 0x1,  0x80, 0x18, 0x1,  0x80, 0x18, 0x1,
0x80, 0x18, 0x1,  0x80, 0x18, 0x1,  0x40, 0x18, 0x2,  0x20, 0x18, 0x4,  0x10, 0x18, 0x8,  0x8,  0x18, 0x10,
0x4,  0x18, 0x20, 0xB,  0xFF, 0xD0, 0x10, 0x0,  0x8,  0x10, 0x0,  0x8,  0x1F, 0xFF, 0xF8, 0x0,  0x0,  0x0
}  //
};


const int pos[7][8][8] PROGMEM={
 {{  0,  0,  0,  0,  0,  0,  0,  0}, // 
  {100,100,100,100,100,100,100,100},  //{ 50, 50, 50, 50, 50, 50, 50, 50},
  { 20, 30, 40, 50, 50, 40, 30, 20},  //{ 10, 10, 20, 30, 30, 20, 10, 10},
  {  5,  5, 10, 25, 25, 10,  5,  5},
  {  0,  0,  0, 20, 20,  0,  0,  0},
  {  5, -5,-10,  0,  0,-10, -5,  5},
  {  5, 10, 10,-20,-20, 10, 10,  5},  //{  5, 10, 10,-20,-20, 10, 10,  5},
  {  0,  0,  0,  0,  0,  0,  0,  0}},
  
 {{-50,-40,-30,-30,-30,-30,-40,-50}, //
  {-40,-20,  0,  0,  0,  0,-20,-40},
  {-30,  0, 10, 15, 15, 10,  0,-30},
  {-30,  5, 15, 20, 20, 15,  5,-30},
  {-30,  0, 15, 20, 20, 15,  0,-30},
  {-30,  5, 10, 15, 15, 10,  5,-30},
  {-40,-20,  0,  5,  5,  0,-20,-40},
  {-50,-40,-30,-30,-30,-30,-40,-50}}, 
  
 {{-20,-10,-10,-10,-10,-10,-10,-20}, //
  {-10,  0,  0,  0,  0,  0,  0,-10},
  {-10,  0,  5, 10, 10,  5,  0,-10},
  {-10,  5,  5, 10, 10,  5,  5,-10},
  {-10,  0, 10, 10, 10, 10,  0,-10},
  {-10, 10, 10, 10, 10, 10, 10,-10},
  {-10,  5,  0,  0,  0,  0,  5,-10},
  {-20,-10,-10,-10,-10,-10,-10,-20}},  

 {{  0,  0,  0,  0,  0,  0,  0,  0}, //
  {  5, 10, 10, 10, 10, 10, 10,  5},
  { -5,  0,  0,  0,  0,  0,  0, -5},
  { -5,  0,  0,  0,  0,  0,  0, -5},
  { -5,  0,  0,  0,  0,  0,  0, -5},
  { -5,  0,  0,  0,  0,  0,  0, -5},
  { -5,  0,  0,  0,  0,  0,  0, -5},
  {  0,  0,  0,  5,  5,  0,  0,  0}},
  
 {{-20,-10,-10, -5, -5,-10,-10,-20}, //
  {-10,  0,  0,  0,  0,  0,  0,-10},
  {-10,  0,  5,  5,  5,  5,  0,-10},
  { -5,  0,  5,  5,  5,  5,  0, -5},
  {  0,  0,  5,  5,  5,  5,  0, -5},
  {-10,  5,  5,  5,  5,  5,  0,-10},
  {-10,  0,  5,  0,  0,  0,  0,-10},
  {-20,-10,-10, -5, -5,-10,-10,-20}},  

 {{-30,-40,-40,-50,-50,-40,-40,-30}, //
  {-30,-40,-40,-50,-50,-40,-40,-30},
  {-30,-40,-40,-50,-50,-40,-40,-30},
  {-30,-40,-40,-50,-50,-40,-40,-30},
  {-20,-30,-30,-40,-40,-30,-30,-20},
  {-10,-20,-20,-20,-20,-20,-20,-10},
  { 10, 10,-10,-10,-10,-10, 10, 10},  //{ 20, 20,  0,  0,  0,  0, 20, 20},
  { 10, 40, 30,  0,  0,  0, 50, 10}}, //{ 20, 30, 10,  0,  0, 10, 30, 20}},

 {{-50,-40,-30,-20,-20,-30,-40,-50}, // 
  {-30,-20,-10,  0,  0,-10,-20,-30},
  {-30,-10, 20, 30, 30, 20,-10,-30},
  {-30,-10, 30, 40, 40, 30,-10,-30},
  {-30,-10, 30, 40, 40, 30,-10,-30},
  {-30,-10, 20, 30, 30, 20,-10,-30},
  {-30,-30,  0,  0,  0,  0,-30,-30},
  {-50,-30,-30,-30,-30,-30,-30,-50}}  
};

//********************************** 
void drawBitmap(int16_t x, int16_t y,
            const uint8_t *bitmap, int16_t w, int16_t h,
            uint16_t color) {
  int16_t i, j, byteWidth = (w + 7) / 8;  
  for(j=0; j<h; j++) {
    for(i=0; i<w; i++ ) {
      if(pgm_read_byte(bitmap + j * byteWidth + i / 8) & (128 >> (i & 7))) {
        M5.Lcd.drawPixel(x+i, y+j, color);
      }      
    }
  }
}
//****************************
#ifndef RETRO_GO
uint8_t music[1000]; 
void tone_volume(uint16_t frequency, uint32_t duration) { 
  float interval=0.001257*float(frequency);  
  float phase=0;
  for (int i=0;i<1000;i++) {
   music[i]=127+126*sin(phase);  
   phase+=interval;
  }   
  music[999]=0;
  int remains=duration;
  for (int i=0;i<duration;i+=200) {   
   if (remains<200) {
    music[remains*999/200]=0;
   }
   M5.Speaker.playMusic(music,5000);  
   remains-=200;
  } 
}
#endif
//****************************
void beep(int leng) {
#ifndef RETRO_GO
  if (sound) M5.Speaker.setVolume(1); else M5.Speaker.setVolume(0);            
#endif
  tone_volume(1000,leng); 
}  
//****************************
void definecolors() {
 CBLACK  =0x0000;
 CBLUE   =0x07FF;  //0x001F;
 CRED    =0xF800;
 CGREEN  =0x07E0;
 CCYAN   =0x07FF;
 CMAGENTA=0xF81F;
 CYELLOW =0xFFE0;
 CWHITE  =0xFFFF;
 CWHITEFIG  =getColor(200,200,140); 
 CGRAY   =0x7BEF;
 CDARK   =getColor(32,32,32); 
 CGRAY2   =getColor(16,16,16); 
 CBLACKF  =getColor(114,75,0);
 CWHITEF  =getColor(180,114,0); 
 CBLACKFIG  =getColor(15,24,8); 
 CBLACKCONT =getColor(160,160,120);  
}
//****************************
uint16_t getColor(uint8_t red, uint8_t green, uint8_t blue)
{
  red   >>= 3;
  green >>= 2;
  blue  >>= 3;
  return (red << 11) | (green << 5) | blue;
}
//****************************
void clearstatus() {
  M5.Lcd.fillRect(240,166,80,20,BLACK);             
  M5.Lcd.drawFastHLine(10,237,220,BLACK);   
  M5.Lcd.drawFastHLine(10,239,220,BLACK);  
}  
//****************************
void setup() {      
  //Serial.begin(115200);
  //Serial.flush();  
  //Serial.println(F("Start"));  
  delay(10);    
  M5.begin(1,1,1,0);  
   
  //Wire.begin();
  prefs.begin("AM_Chess", false);  
            
  // M5.Lcd.setBrightness(200);    // BRIGHTNESS = MAX 255
  M5.Lcd.fillScreen(BLACK);     // CLEAR SCREEN
  M5.Lcd.setRotation(3);        // SCREEN ROTATION = 0  
  definecolors();
  beep(100);      
  for (int i=0;i<MAXSTEPS;i++) {
    steps[i].x1=0; steps[i].y1=0;
    steps[i].x2=0; steps[i].y2=0;
    steps[i].fig1=0; steps[i].fig2=0;
    steps[i].check=0;
    steps[i].type=0;
    steps[i].weight=0;
  }     
  M5.Lcd.setTextColor(getColor(230,230,200));
  M5.Lcd.setTextSize(2);  
  M5.Lcd.setCursor(50,30); M5.Lcd.print("Arduino Mega Chess");
  M5.Lcd.setCursor(88,50); M5.Lcd.print("for M5Stack");
  M5.Lcd.setTextColor(CGRAY);
  M5.Lcd.setCursor(62,70); M5.Lcd.print("by Sergey Urusov");
  M5.Lcd.setTextSize(1);  
  M5.Lcd.setCursor(100,95); M5.Lcd.print("urusovsv@gmail.com");
  M5.Lcd.setCursor(85,110); M5.Lcd.print("version 1.0, engine 1.4");
#ifdef RETRO_GO
  M5.Lcd.setCursor(92,220); M5.Lcd.print("press any key to start");
#else
  M5.Lcd.setCursor(80,220); M5.Lcd.print("press any key to READ this");
#endif
  M5.Lcd.setTextColor(CWHITEFIG);
  M5.Lcd.setTextSize(1);  
  M5.Lcd.setCursor(70,145); M5.Lcd.print("D-pad  move the cursor");
  M5.Lcd.setCursor(70,160); M5.Lcd.print("A      pick up / put down");
  M5.Lcd.setCursor(70,175); M5.Lcd.print("B      cancel");
  M5.Lcd.setCursor(70,190); M5.Lcd.print("Start  menu");
  
#ifdef RETRO_GO
  if (retro_go_resuming()) return; //the saved game is drawn by the main loop
#endif
  uint32_t tim=millis();
  while (millis()-tim<15000) { 
     M5.update();
    if (M5.BtnA.wasPressed()||M5.BtnB.wasPressed()||M5.BtnStart.wasPressed()) {
#ifndef RETRO_GO
      beep(100);
      M5.Lcd.fillRect(75,220,180,12,CBLACK);    
      M5.Lcd.setTextColor(CGRAY);
      M5.Lcd.setCursor(77,220); M5.Lcd.print("press any key to ENTER game");
      while (millis()-tim<30000) { 
        M5.update();
        if (M5.BtnA.wasPressed()||M5.BtnB.wasPressed()||M5.BtnStart.wasPressed()) break;
      }
#endif
      break;   
    }
  }
  beep(100);      
  M5.Lcd.fillScreen(BLACK);     // CLEAR SCREEN
  initboard();
}
//****************************
void initboard() {        
  for (int i=0;i<8;i++)
   for (int j=0;j<8;j++) poledisp[j][i]=-100; //          
  M5.Lcd.fillScreen(CBLACK);      
  M5.Lcd.setTextColor(CGRAY);
  M5.Lcd.setTextSize(1);  
  for (int j=1;j<9;j++) {
   M5.Lcd.setCursor(0,j*28-17);  
   if (rotate) M5.Lcd.print(j); else M5.Lcd.print(9-j);
  }
  for (byte i=1;i<9;i++) { 
   M5.Lcd.setCursor(i*28-9,227);    
   if (rotate) M5.Lcd.print(char(96+9-i)); else M5.Lcd.print(char(96+i));  
  }         
  initscreen();          
}
//****************************
void initscreen() {        
 show_board();   
 show_steps();      
}
//****************************
void loop() {        
  gui();  
  if (solving) {        
    for (int i=1;i<3;i++) { tone_volume(400+400*i,100); delay(70); }       
    hidden=false;
    lastscore=solve_step();          
    float tim=float(millis()-starttime)/1000;
    for (int i=2;i>=1;i--) { tone_volume(400+400*i,100); delay(70); }
    if (lastscore>-9000&&lastscore!=8999) {             
      movestep(cur_step);       
      cur_step++; steps[cur_step].fig1=0; 
    }     
    initscreen();            
    animate_step(cur_step-1,false);    
    clearstatus();    
    if (lastscore>9000) {       
      M5.Lcd.setTextSize(1);    
      M5.Lcd.setTextColor(CGREEN,CBLACK);       
      M5.Lcd.setCursor(260,176); 
      if (lastscore<9999) {
       M5.Lcd.print("# in "); 
       M5.Lcd.print((9999-lastscore)/2+1); M5.Lcd.print(F(" st"));        
      } else M5.Lcd.print("Checkmate"); 
    } else if (lastscore<-9000) {
      M5.Lcd.setTextSize(1);    
      M5.Lcd.setTextColor(CRED,CBLACK);       
      M5.Lcd.setCursor(260,176);  
      steps[cur_step].fig1=0; 
      M5.Lcd.print("GIVE UP!");       
      show_steps();
    } else if (lastscore==8999) { //Draw
      M5.Lcd.setTextSize(1);    
      M5.Lcd.setTextColor(CYELLOW);       
      M5.Lcd.setCursor(260,176); 
      M5.Lcd.print("Draw");       
    }         
    M5.Lcd.setTextSize(1);    
    M5.Lcd.setTextColor(CGRAY);       
    M5.Lcd.setCursor(240,176); 
    M5.Lcd.print(tim,0); 
    M5.Lcd.print("s ");    
    if (abs(lastscore)<5000) {   
     M5.Lcd.print(lastscore);     
    }    
    M5.Lcd.setCursor(240,166); 
    M5.Lcd.print(count); 
    M5.Lcd.print("pos");   
    Serial.print(F("Positions estimated=")); Serial.println(count);
    Serial.print(F("Time=")); Serial.print(tim,1); Serial.println("s");    
    Serial.print(F("Speed=")); Serial.print(count/tim,1); Serial.println("nps");    
    lastpressedany=millis();        
  }
  delay(10);  
  
  
}
//****************************
void load_moves() {
 start_var=cur_step+21;
 only_action=false;     
 lastbest.fig1=0;
 steps[0].fig1=0; 
 load_variants(cur_step);    
 int cv=cur_var; 
 hidden=true;
 solve_step();
 cur_var=cv; 
 sort_variants(cur_step+21,cur_step+20+cur_var);      
 
}
//********************************** 
//Reads the d-pad, which is a resistor ladder on two ADC pins
signed char dpad_raw() {
#ifdef RETRO_GO
  return retro_go_dpad();
#else
  int y=analogRead(DPAD_Y_PIN);
  if (y>DPAD_UP) return DUP;
  if (y>DPAD_DOWN) return DDOWN;
  int x=analogRead(DPAD_X_PIN);
  if (x>DPAD_LEFT) return DLEFT;
  if (x>DPAD_RIGHT) return DRIGHT;
  return DNONE;
#endif
}
//********************************** 
//Debounced direction: reported once per press, then repeated while held
signed char dpad_pressed() {
static signed char last=DNONE,held=DNONE;
static unsigned long changed=0,next=0;
  signed char d=dpad_raw();
  unsigned long now=millis();
  if (d!=last) { last=d; changed=now; return DNONE; }
  if (now-changed<15) return DNONE; //the reading passes through other directions on release
  if (d!=held) { held=d; next=now+350; return d; }
  if (d!=DNONE&&(long)(now-next)>=0) { next=now+130; return d; }
  return DNONE;
}
//********************************** 
//Finds a legal move, to_j=-1 matches any destination, type=-1 any type. Returns -1 if none
int find_move(int from_i,int from_j,int to_i,int to_j,int type) {
  for (int v=cur_step+21;v<cur_step+21+cur_var;v++)
    if (steps[v].y1==from_i&&steps[v].x1==from_j&&
        (to_j<0||(steps[v].y2==to_i&&steps[v].x2==to_j))&&
        (type<0||steps[v].type==type)) return v;
  return -1;
}
//********************************** 
void draw_frame(int i,int j,uint16_t color,boolean thick) {
  if (rotate) { i=7-i; j=7-j; }
  M5.Lcd.drawRect(i*28+8,j*28+1,27,27,color);
  if (thick) M5.Lcd.drawRect(i*28+9,j*28+2,25,25,color);
}
//********************************** 
//Redraws a square with its cursor, selection and legal move marks
void draw_square(int i,int j) {
  show_fig(i,j);
  if (sel_i>=0) {
    if (i==sel_i&&j==sel_j) draw_frame(i,j,CYELLOW,true);
     else if (find_move(sel_i,sel_j,i,j,-1)>=0) draw_frame(i,j,CGREEN,true);
  }
  if (i==cursor_i&&j==cursor_j) {
    draw_frame(i,j,CCYAN,true);
    if (sel_i>=0&&find_move(sel_i,sel_j,i,j,-1)>=0) { //keep a legal target recognizable under the cursor
      int ii=i,jj=j;
      if (rotate) { ii=7-i; jj=7-j; }
      M5.Lcd.drawRect(ii*28+10,jj*28+3,23,23,CGREEN);
    }
  }
}
//********************************** 
//Selects the piece on a square, i=-1 clears the selection
void select_square(int i,int j) {
  int old_i=sel_i,old_j=sel_j;
  sel_i=-1;
  if (old_i>=0) {
    draw_square(old_i,old_j);
    for (int v=cur_step+21;v<cur_step+21+cur_var;v++)
      if (steps[v].y1==old_i&&steps[v].x1==old_j) draw_square(steps[v].y2,steps[v].x2);
  }
  if (i<0) return;
  sel_i=i; sel_j=j;
  draw_square(i,j);
  for (int v=cur_step+21;v<cur_step+21+cur_var;v++)
    if (steps[v].y1==i&&steps[v].x1==j) draw_square(steps[v].y2,steps[v].x2);
}
//********************************** 
void hide_last_move() {
  if (!moveshown) return;
  moveshown=false;
  animate_step(cur_step-1,true);
}
//********************************** 
void show_promotion() {
  clearstatus();
  M5.Lcd.setTextSize(1);
  M5.Lcd.setTextColor(CYELLOW);
  M5.Lcd.setCursor(242,166); M5.Lcd.print("Promote to:");
  M5.Lcd.setCursor(242,176);
  switch (promotion) {
  case 7: M5.Lcd.print("< Queen >"); break;
  case 6: M5.Lcd.print("< Rook >"); break;
  case 5: M5.Lcd.print("< Bishop >"); break;
  case 4: M5.Lcd.print("< Knight >"); break;
  }
}
//********************************** 
void play_move(int v) {
  step_type move=steps[v];
  select_square(-1,-1);
  show_fig(cursor_i,cursor_j);
  promotion=0;
  movesload=0;
  tone_volume(600,100);
  steps[cur_step]=move;
  movestep(cur_step);
  cur_step++; steps[cur_step].fig1=0;
  initscreen();
  animate_step(cur_step-1,false);
  clearstatus();
}
//********************************** 
//Player's turn: move the cursor, pick up a piece and put it down
void board_input(signed char d) {
  if (moveshown&&(d!=DNONE||M5.BtnA.wasPressed()||M5.BtnB.wasPressed())) {
    hide_last_move();
    draw_square(cursor_i,cursor_j);
  }
  if (promotion) { //choosing the new piece
    if (d==DLEFT||d==DUP) { promotion++; if (promotion>7) promotion=4; show_promotion(); }
    if (d==DRIGHT||d==DDOWN) { promotion--; if (promotion<4) promotion=7; show_promotion(); }
    if (M5.BtnA.wasPressed()) play_move(find_move(sel_i,sel_j,cursor_i,cursor_j,promotion));
     else if (M5.BtnB.wasPressed()) { promotion=0; clearstatus(); }
    return;
  }
  if (d!=DNONE) {
    int di=0,dj=0;
    if (d==DLEFT) di=-1;
    if (d==DRIGHT) di=1;
    if (d==DUP) dj=-1;
    if (d==DDOWN) dj=1;
    if (rotate) { di=-di; dj=-dj; } //directions follow the screen
    int old_i=cursor_i,old_j=cursor_j;
    cursor_i=(cursor_i+di+8)%8;
    cursor_j=(cursor_j+dj+8)%8;
    draw_square(old_i,old_j);
    draw_square(cursor_i,cursor_j);
  }
  if (M5.BtnB.wasPressed()) { select_square(-1,-1); return; }
  if (!M5.BtnA.wasPressed()) return;
  if (sel_i==cursor_i&&sel_j==cursor_j) { select_square(-1,-1); return; }
  if (sel_i>=0) {
    int v=find_move(sel_i,sel_j,cursor_i,cursor_j,-1);
    if (v>=0) {
      if (steps[v].type>3) { promotion=7; show_promotion(); }
       else play_move(v);
      return;
    }
  }
  if (find_move(cursor_i,cursor_j,-1,-1,-1)>=0) { beep(5); select_square(cursor_i,cursor_j); }
   else beep(100); //no legal move from here
}
//********************************** 
void menu_input(signed char d) {
#ifdef RETRO_GO
  int items=submenu?3:5; //no USB
#else
  int items=submenu?4:5;
#endif
  if (d==DUP||d==DLEFT) { menu--; if (menu<1) menu=items; show_menu(); }
  if (d==DDOWN||d==DRIGHT) { menu++; if (menu>items) menu=1; show_menu(); }
  if (M5.BtnA.wasPressed()) { menu_action(); return; }
  if (M5.BtnB.wasPressed()) {
    if (submenu) { submenu=0; menu=3; } else menu=0;
    show_menu();
  }
}
//********************************** 
void menu_action() {
      beep(5);
      switch (menu) {
       case 1: 
       if (submenu) { //new game
        beep(200);        
        cur_step=1;
        steps[1].fig1=0;
        for (int i=0;i<8;i++)
         for (int j=0;j<8;j++) pole[j][i]=(signed char)pgm_read_byte(&polestart[j][i]);                 
        cursor_i=-1;
        kingpositions();        
        initboard();
        clearstatus();
        menu=0;
        initscreen();               
        show_menu();                               
       } else if (cur_step>1) { // 
        beep(100);                
        cur_step--;       
        animate_step(cur_step,true);
        lastscore=0;              
        backstep(cur_step);               
        steps[cur_step].fig1=0;
        lastscore=0;              
        show_board();       
        menu=0;
        show_steps();               
        clearstatus();       
        return;         
       } break;
       case 2:  
        if (submenu) { //load game
#ifdef RETRO_GO
         retro_go_load();
         return;
#else
         short cur_step_=prefs.getShort("cur_step");
         short limit_=prefs.getShort("limit");
         //the current game is only replaced once the whole save has been read
         if (cur_step_<1||cur_step_>=MAXSTEPS||limit_<0||limit_>2||
             prefs.getBytes("pole",pole0,sizeof(pole0))!=sizeof(pole0)||
             prefs.getBytes("steps",steps,sizeof(step_type)*cur_step_)!=sizeof(step_type)*cur_step_) {
          beep(1000);
          menu=0;
          show_menu();
          clearstatus();
          M5.Lcd.setTextColor(CRED);
          M5.Lcd.setCursor(242,166); M5.Lcd.print("No saved game");
          return;
         }
         memcpy(pole,pole0,sizeof(pole));
         initboard();
         cur_step=cur_step_; limit=limit_;
         sound=prefs.getBool("sound");
         rotate=prefs.getBool("rotate");
         beep(100);
         //File file = SD.open("/AM_Chess.sav"); 
         //if (file)  {
         // Serial.println("file open"); 
         // file.read((uint8_t*)pole,64);           
         // uint8_t c[sizeof(step_type)];           
         // file.read(c,sizeof(cur_step)); memcpy(&cur_step,c,sizeof(cur_step));                        
         // file.read(c,sizeof(limit)); memcpy(&limit,c,sizeof(limit));                        
         // file.read(c,sizeof(sound)); memcpy(&sound,c,sizeof(sound));                        
         // step_type t;
         // for (int i=1;i<cur_step;i++) {
         //  t=steps[i];            
         //  file.read(c,sizeof(step_type));
         //  memcpy(&t,c,sizeof(step_type));                       
         // }          
         // file.close();  
         // beep(100);
        //} else { beep(1000); Serial.println("SD card error!"); } 
         steps[0].fig1=0;         
         steps[cur_step].fig1=0;  
         cursor_i=-1;
         initboard();    
         kingpositions();
         clearstatus();
         menu=0;
         show_menu();                       
         initscreen();         
         return;       
#endif
       } else { // 
        beep(100); 
        rotate=!rotate;                
        cursor_i=-1;
        initboard();            
        return;
       } break;  
       case 3: 
       if (submenu) { //save game
#ifdef RETRO_GO
         retro_go_save();
         return;
#else
         prefs.putShort("cur_step",cur_step);
         prefs.putShort("limit",limit);
         prefs.putBool("sound",sound);
         prefs.putBool("rotate",rotate);
         prefs.putBytes("pole",pole,sizeof(pole)); 
         prefs.putBytes("steps",steps,sizeof(step_type)*cur_step); 
         beep(50); delay(50); beep(50); delay(50); beep(50);                                 
        //File file = SD.open("/AM_Chess.sav", FILE_WRITE);                
        //if (file) {          
        //  Serial.println("file open for write"); 
        //  file.write((const uint8_t*)pole,64);             
        //  uint8_t c[sizeof(step_type)];   
        //  memcpy(c,&cur_step,sizeof(cur_step)); file.write(c,sizeof(cur_step));                               
        //  memcpy(c,&limit,sizeof(limit)); file.write(c,sizeof(limit));                               
        //  memcpy(c,&sound,sizeof(sound)); file.write(c,sizeof(sound));                                          
        //  step_type t;
        //  for (int i=1;i<cur_step;i++) {
        //   t=steps[i];
        //   memcpy(c,&t,sizeof(step_type));
        //   file.write(c,sizeof(step_type));                       
        //  }          
        //  file.close();  
        //  beep(100);
        //} else { beep(1000); Serial.println("SD card error!"); } 
        menu=0; 
        show_menu();                       
        return;         
#endif
       } else { // Game 
        submenu=1; menu=1;
        show_menu();
       } break;  
       case 4: 
        if (submenu) { //   USB
          if (!load_usb()) return;
          limit=2;
          cursor_i=-1;
          beep(200);                
          menu=0;      
          initboard();    
          kingpositions();        
          clearstatus();
          initscreen();                       
          return;          
        } else { //
         beep(100);  
         limit++; if (limit>2) limit=0;       
         show_menu();
         return;
        } 
       case 5: //
        if (sound==1) { beep(100); sound=0; } else { sound=1; beep(200); }       
        show_menu();
        return; 
      } //switch
}
//********************************** 
void gui() {  
   if (isstatus) {
    if (millis()-quitime>1000) {
     if (isstatus) show_status(); 
     quitime=millis();
    }    
   }   
   M5.update(); 

   if (isstatus) { //the engine is searching, this is called from inside the search
    if (!solving) return;
    if (hidden) { //preparing the player's moves, any input ends it early
     static unsigned long lastread=0;
     if (millis()-lastread>20) {
      lastread=millis();
      if (dpad_raw()!=DNONE) solving=false;
     }
     if (M5.BtnA.wasPressed()) solving=false;
    } else if (M5.BtnA.wasPressed()) { //make the engine move now
     beep(100);
     solving=false;
    }
    return;
   }

   signed char d=dpad_pressed();
   if (d!=DNONE||M5.BtnA.wasPressed()||M5.BtnB.wasPressed()||M5.BtnStart.wasPressed()) lastpressedany=millis();

   if (M5.BtnStart.wasPressed()) { //open or close the menu
    if (menu==0) {
     hide_last_move();
     if (movesload) { select_square(-1,-1); show_fig(cursor_i,cursor_j); }
     if (promotion) { promotion=0; clearstatus(); }
     movesload=0;
     menu=1;
    } else menu=0;
    submenu=0;
    beep(50);
    show_menu();
    return;
   }
   if (menu) { menu_input(d); return; }

   if (rotate==cur_step%2) { // AI
    if (M5.BtnA.wasPressed()) {
     solving=true;
     animate_step(cur_step,false);
     return;
    }
    if (millis()>lastpressedany+3000) {
     delay(100);            
     solving=true;     
     Serial.println(F("\nAutostart solving!"));     
     return;    
    }
    float angle=3.1416-6.2832*(millis()-lastpressedany)/3000;
    M5.Lcd.drawLine(308,175,308+9*sin(angle),175+9*cos(angle),CGRAY);   
    delay(20);    
    return;
   }
 
   if (!movesload) {
    load_moves();
    movesload=1;
    moveshown=true;
    if (cursor_i<0) { cursor_i=4; cursor_j=(cur_step%2==1)?6:1; } //king's pawn
    draw_square(cursor_i,cursor_j);
    return; //buttons were read again during the search
   }            
   board_input(d);
}
//********************************** 
void animate_step(int nstep, boolean hide) {     
uint16_t color=getColor(220,220,200);   
 if (!hide&&nstep-1>0&&steps[nstep-1].fig1!=0) animate_step(nstep-1,true); 
 if (nstep<1||steps[nstep].fig1==0) return;
 int j=steps[nstep].x1;
 int dj=steps[nstep].x2-steps[nstep].x1;
 int i=steps[nstep].y1;
 int di=steps[nstep].y2-steps[nstep].y1; 
 if (di!=0) di=di/abs(di); 
 if (dj!=0) dj=dj/abs(dj);  
 if (hide) show_fig(i,j);
 while (j!=steps[nstep].x2||i!=steps[nstep].y2) {  
  show_fig(i,j); 
  if (!hide) 
   if (!rotate) M5.Lcd.drawRect(i*28+8,j*28+1,27,27,color);    
    else M5.Lcd.drawRect((7-i)*28+8,(7-j)*28+1,27,27,color);    
  int mj=0;  
  if (j!=steps[nstep].x2) { j+=dj; mj=1; }   
  if (abs(steps[nstep].fig1)==fn&&mj==1) continue;
  if (i!=steps[nstep].y2) i+=di;  
 } 
 show_fig(i,j); 
 if (!hide) 
  if (!rotate) M5.Lcd.drawRect(i*28+8,j*28+1,27,27,color);    
   else M5.Lcd.drawRect((7-i)*28+8,(7-j)*28+1,27,27,color);     
}
//********************************** 
void show_status() {               
   if (rotate!=cur_step%2) return;
   int tim=(millis()-starttime)/1000; 
   int cur=220000*tim/(limittime-starttime);
   if (cur>220) { cur=220; solving=false; }      
   M5.Lcd.drawFastHLine(10,237,cur,CGRAY);                  
   M5.Lcd.drawFastHLine(10,239,progress*2,CGRAY);    
   int m=tim/60;
   int s=tim%60;
   M5.Lcd.setTextWrap(1);
   M5.Lcd.setTextColor(CGRAY);
   M5.Lcd.setTextSize(1);
   M5.Lcd.fillRect(240,166,80,10,CBLACK);                
   M5.Lcd.setCursor(242,166); 
   if (m>0) { M5.Lcd.print(m); M5.Lcd.print(":"); }
   if (s>0) {
    if (s<10&&m>0) M5.Lcd.print("0"); 
    M5.Lcd.print(s);
   } else if (m>0) M5.Lcd.print("00"); else M5.Lcd.print("0");   
   M5.Lcd.setCursor(280,166);   
   M5.Lcd.print(cur_level);   
   M5.Lcd.setCursor(242,176); 
   if (cur_step%2==1) M5.Lcd.setTextColor(CWHITE); else M5.Lcd.setTextColor(CGRAY);   
   if (lastbest.fig1!=steps[0].fig1||lastbest.x1!=steps[0].x1||lastbest.y1!=steps[0].y1||
       lastbest.x2!=steps[0].x2||lastbest.y2!=steps[0].y2) {     
     lastbest=steps[0];         
     M5.Lcd.fillRect(240,176,80,10,CBLACK);                  
     M5.Lcd.setCursor(242,176);
     M5.Lcd.setTextColor(CGRAY);     
     M5.Lcd.print(str_step(0));    
     blinkstep=0;
   }  
   if (steps[0].fig1!=0&&blinkstep==0&&tim>5) {
    signed char poleb[8][8];     
    for (int i=0;i<8;i++)
     for (int j=0;j<8;j++) { poleb[j][i]=pole[j][i]; pole[j][i]=pole0[j][i]; }         
    movestep(0);    
    show_board(); 
    delay(100);  
    backstep(0);   
    show_board();      
    for (int i=0;i<8;i++)
     for (int j=0;j<8;j++) pole[j][i]=poleb[j][i];           
    kingpositions();  
   }
   blinkstep++;      
   if (blinkstep>2) blinkstep=0;              
}
//****************************
void show_fig(int i,int j) {
uint16_t color,color_cont;  
   color=CBLACKF;   
   if ((i+j+2)%2==0) color=CWHITEF;           
   int jj=j, ii=i;
   if (rotate) { jj=7-j; ii=7-i; }   
   M5.Lcd.fillRect(ii*28+7,jj*28,29,29,color);    
   M5.Lcd.drawRect(ii*28+7,jj*28,29,29,CGRAY);  
   color=CBLACKFIG; color_cont=CBLACKCONT;  //CGRAY;
   if (pole[j][i]>0) { color=CWHITEFIG; color_cont=CBLACK; }
   if (pole[j][i]!=0) {
    drawBitmap(ii*28+10, jj*28+3,&fig[(int)abs(pole[j][i])-1][0], 24, 24,color);          
    drawBitmap(ii*28+10, jj*28+3,&fig_cont[(int)abs(pole[j][i])-1][0], 24, 24,color_cont);     
   }
}
//****************************
void show_board() {   
 for (int i=0;i<8;i++)
  for (int j=0;j<8;j++) {
    if (poledisp[j][i]!=pole[j][i]) show_fig(i,j);      
    poledisp[j][i]=pole[j][i];
  }  
}
//********************************** 
boolean load_usb() {
char s='x',i=0,j=0;  boolean load=false; 
  Serial.println(F("Wait for FEN position"));
  for (int i=0;i<8;i++)
      for (int j=0;j<8;j++) {
        pole0[j][i]=pole[j][i];
        pole[j][i]=(char)pgm_read_byte(&polezero[j][i]);                 
      }       
  clearstatus();
  M5.Lcd.setTextSize(1);
  M5.Lcd.setTextColor(CGRAY);
  M5.Lcd.setCursor(242,166); M5.Lcd.print("Waiting USB");
  M5.Lcd.setCursor(242,176); M5.Lcd.print("B: cancel");
  while (Serial.available()==0) {
    M5.update();
    if (M5.BtnB.wasPressed()) {
      for (int i=0;i<8;i++)
        for (int j=0;j<8;j++) pole[j][i]=pole0[j][i];
      clearstatus();
      return false;
    }
    delay(20);
  }
  while (s!=' ') {
    s=Serial.read();       
    if (i>7) { i=0; j++; }
    if (!getpole(j,i)) break;
    switch (s) {      
    case '/': i=0; break;  
    case 'p': pole[j][i]=-fp; i++; break;
    case 'P': pole[j][i]=fp; i++; break;
    case 'n': pole[j][i]=-fn; i++; break;
    case 'N': pole[j][i]=fn; i++; break;
    case 'b': pole[j][i]=-fb; i++; break;
    case 'B': pole[j][i]=fb; i++; break;
    case 'r': pole[j][i]=-fr; i++; break;
    case 'R': pole[j][i]=fr; i++; break;
    case 'q': pole[j][i]=-fq; i++; break;
    case 'Q': pole[j][i]=fq; i++; break;
    case 'k': pole[j][i]=-fk; i++; break;
    case 'K': pole[j][i]=fk; i++; break;
    case '1': i++; break;
    case '2': i+=2; break;
    case '3': i+=3; break;
    case '4': i+=4; break;
    case '5': i+=5; break;
    case '6': i+=6; break;
    case '7': i+=7; break;
    case '8': i=0; j++; break;    
    case ' ': break;    
    }    
    delay(20);
    if (i+j>0&&Serial.available()==0) break;
  }  
  s=0;
  if (Serial.available()>0) s=Serial.read();
  while (Serial.available()>0) Serial.read();
  if (s=='w'||s==0) { cur_step=1; load=true; rotate=1; }
   else if (s=='b') { cur_step=2; load=true; rotate=0; }
     else load=false;  
  if (load) {
     steps[1].fig1=0; steps[2].fig1=0;
     Serial.println(F("Position loaded"));
  } else {  
    for (int i=0;i<8;i++)
      for (int j=0;j<8;j++) 
        pole[j][i]=pole0[j][i];     
  }   
  return load;  
}
//********************************** 
String str_step(int i) {
  String s="";
   if (steps[i].fig1==0) return s;
   if (steps[i].type==2) s="0-0";
    else if (steps[i].type==3) s="0-0-0";
   else  {
    if (abs(steps[i].fig1)>1) s=fig_symb[(int)abs(steps[i].fig1)];   
    if (abs(steps[i].fig1<5)) {
     s=s+char(97+steps[i].y1);  
     s=s+String(8-steps[i].x1);    
     if (steps[i].fig2==0) s=s+"-";    
    }
    if (steps[i].fig2!=0) {
      s=s+"x";    
      if (abs(steps[i].fig2)>1) s=s+fig_symb[(int)abs(steps[i].fig2)];
    }    
    s=s+char(97+steps[i].y2);  
    s=s+String(8-steps[i].x2);
   } 
   if (steps[i].type>3) s=s+fig_symb[steps[i].type-2];
   if (steps[i].check==1) s=s+"+"; else 
    if (steps[i].check==2) s=s+"#";
   return s;
}
//****************************
void show_steps() {
uint16_t color=getColor(200,200,180);  
  M5.Lcd.fillRect(234,0,90,160,getColor(8,8,8));  
  M5.Lcd.fillRect(234,0,90,24,CDARK);  
  M5.Lcd.setTextSize(1); 
  M5.Lcd.setTextColor(getColor(160,160,140),CDARK);    
  M5.Lcd.setCursor(241,2);    
  M5.Lcd.print(" ArduinoMega"); 
  M5.Lcd.setCursor(240,14);    
  M5.Lcd.print("Chess M5Stack");   
  int i=1; int y=27;  
  int cur=(cur_step+1)/2; //   
  int lim_step=cur_step;         
  if (cur>6) i=cur-5;
  while (i<=cur&&y<140) { //     
    M5.Lcd.setCursor(240,y);    
    M5.Lcd.setTextColor(CGRAY);    
    M5.Lcd.print(i); 
    M5.Lcd.print(". ");     
    if (i*2-1==cur_step-1) M5.Lcd.setTextColor(color);    
    if (steps[i*2-1].fig1!=0) M5.Lcd.print(str_step(i*2-1));
    if (steps[i*2].fig1==0||i*2>lim_step) break;            
    M5.Lcd.setTextColor(CBLACK);    
    M5.Lcd.setCursor(240,y+10);    
    M5.Lcd.print(i); 
    M5.Lcd.print("  "); 
    M5.Lcd.setTextColor(CGRAY);            
    if (i*2==cur_step-1) M5.Lcd.setTextColor(color);    
    M5.Lcd.print(str_step(i*2));    
    i++; y+=22; 
  }
  show_menu();
}
//****************************
void show_menu() {
uint16_t color=getColor(220,220,200);
  if (menu==0) submenu=0;
  
  M5.Lcd.fillRect(233,190,86,50,CBLACK);    
  M5.Lcd.setTextSize(1);   
  if (menu==1) M5.Lcd.setTextColor(CBLACK,CBLUE); else M5.Lcd.setTextColor(color,CGRAY2);   
  if (submenu) {
    M5.Lcd.setCursor(242,190); M5.Lcd.print(" New Game "); 
  } else {  
   M5.Lcd.setCursor(233,190); M5.Lcd.print(" Back "); 
  } 
  if (menu==2) M5.Lcd.setTextColor(CBLACK,CBLUE); else M5.Lcd.setTextColor(color,CGRAY2);   
  if (submenu) {
    M5.Lcd.setCursor(242,203); M5.Lcd.print(" Load Game "); 
  } else {    
   M5.Lcd.setCursor(271,190); M5.Lcd.print(" Rotate "); 
  } 
  if (menu==3) M5.Lcd.setTextColor(CBLACK,CBLUE); else M5.Lcd.setTextColor(color,CGRAY2);   
  if (submenu) {
    M5.Lcd.setCursor(242,216); M5.Lcd.print(" Save Game ");   
  } else {    
   M5.Lcd.setCursor(242,203); M5.Lcd.print(" Game menu ");   
  } 
  if (menu==4) M5.Lcd.setTextColor(CBLACK,CBLUE); else M5.Lcd.setTextColor(color,CGRAY2);   
  if (submenu) {
#ifndef RETRO_GO
    M5.Lcd.setCursor(242,229); M5.Lcd.print(" USB FEN "); 
#endif
  } else {    
   M5.Lcd.setCursor(242,216); M5.Lcd.print(" Level "); 
   switch (limit) {
   case 0: M5.Lcd.print("LOW "); break;
   case 1: M5.Lcd.print("MED "); break;
   case 2: M5.Lcd.print("HIGH"); break;
   }   
  }   
  if (menu==5) M5.Lcd.setTextColor(CBLACK,CBLUE); else M5.Lcd.setTextColor(color,CGRAY2);   
  if (submenu) {
  } else {    
   M5.Lcd.setCursor(242,227); M5.Lcd.print(" Sound ");  
   if (sound) M5.Lcd.print("ON  "); else M5.Lcd.print("OFF ");
  } 
}

//****************************
boolean getdiagrowcheckw(signed char dj,signed char di) { //    
signed char d,j1,i1;           
   j1=WKJ; i1=WKI;
   for (d=1;d<8;d++) {    
    j1+=dj; i1+=di;
    if (getpole(j1,i1)) {      
      if (pole[j1][i1]==-fq||pole[j1][i1]==-fb) return true;      
      if (pole[j1][i1]!=0) break;      
    } else break;
   }
   return false;
}
//****************************
boolean getdiagrowcheckb(signed char dj,signed char di) { //    
signed char d,j1,i1;           
   j1=BKJ; i1=BKI;
   for (d=1;d<8;d++) {    
    j1+=dj; i1+=di;
    if (getpole(j1,i1)) {      
      if (pole[j1][i1]==fq||pole[j1][i1]==fb) return true;      
      if (pole[j1][i1]!=0) break;      
    } else break;
   }
   return false;
}
//****************************
boolean getstreightrowcheckw(signed char dj,signed char di) { //   - 
signed char d,j1,i1;  
   j1=WKJ; i1=WKI;
   for (d=1;d<8;d++) {    
    j1+=dj; i1+=di;    
    if (getpole(j1,i1)) {      
      if (pole[j1][i1]==-fq||pole[j1][i1]==-fr) return true;      
      if (pole[j1][i1]!=0) break;      
    } else break;
   }
   return false;
}
//****************************
boolean getstreightrowcheckb(signed char dj,signed char di) { //   - 
signed char d,j1,i1;  
   j1=BKJ; i1=BKI;
   for (d=1;d<8;d++) {    
    j1+=dj; i1+=di;    
    if (getpole(j1,i1)) {      
      if (pole[j1][i1]==fq||pole[j1][i1]==fr) return true;      
      if (pole[j1][i1]!=0) break;      
    } else break;
   }
   return false;
}
//****************************
boolean get_check(signed char king) { //      
  if (king==fk) { //             
    if (getdiagrowcheckw(-1, 1)) return true;    
    if (getdiagrowcheckw(-1,-1)) return true;              
    if (getdiagrowcheckw( 1,-1)) return true;
    if (getdiagrowcheckw( 1, 1)) return true;    
    if (getstreightrowcheckw(-1, 0)) return true;                  
    if (getstreightrowcheckw( 0, 1)) return true;    
    if (getstreightrowcheckw( 0,-1)) return true;    
    if (getstreightrowcheckw( 1, 0)) return true;            
    if (getpole(WKJ-2,WKI-1)&&pole[WKJ-2][WKI-1]==-fn) return true;           
    if (getpole(WKJ-2,WKI+1)&&pole[WKJ-2][WKI+1]==-fn) return true;            
    if (getpole(WKJ-1,WKI-2)&&pole[WKJ-1][WKI-2]==-fn) return true;        
    if (getpole(WKJ-1,WKI+2)&&pole[WKJ-1][WKI+2]==-fn) return true;        
    if (getpole(WKJ+1,WKI-2)&&pole[WKJ+1][WKI-2]==-fn) return true;        
    if (getpole(WKJ+1,WKI+2)&&pole[WKJ+1][WKI+2]==-fn) return true;        
    if (getpole(WKJ+2,WKI-1)&&pole[WKJ+2][WKI-1]==-fn) return true;        
    if (getpole(WKJ+2,WKI+1)&&pole[WKJ+2][WKI+1]==-fn) return true;              
    if (getpole(WKJ-1,WKI-1)&&pole[WKJ-1][WKI-1]==-fp) return true;    
    if (getpole(WKJ-1,WKI+1)&&pole[WKJ-1][WKI+1]==-fp) return true;                
  } else { //                 
    if (getdiagrowcheckb( 1,-1)) return true;
    if (getdiagrowcheckb( 1, 1)) return true;
    if (getdiagrowcheckb(-1, 1)) return true;
    if (getdiagrowcheckb(-1,-1)) return true;      
    if (getstreightrowcheckb( 1, 0)) return true;    
    if (getstreightrowcheckb( 0, 1)) return true;
    if (getstreightrowcheckb( 0,-1)) return true;
    if (getstreightrowcheckb(-1, 0)) return true;              
    if (getpole(BKJ+2,BKI-1)&&pole[BKJ+2][BKI-1]==fn) return true;    
    if (getpole(BKJ+2,BKI+1)&&pole[BKJ+2][BKI+1]==fn) return true;            
    if (getpole(BKJ+1,BKI-2)&&pole[BKJ+1][BKI-2]==fn) return true;    
    if (getpole(BKJ+1,BKI+2)&&pole[BKJ+1][BKI+2]==fn) return true;                
    if (getpole(BKJ-1,BKI-2)&&pole[BKJ-1][BKI-2]==fn) return true;    
    if (getpole(BKJ-1,BKI+2)&&pole[BKJ-1][BKI+2]==fn) return true;    
    if (getpole(BKJ-2,BKI-1)&&pole[BKJ-2][BKI-1]==fn) return true;   
    if (getpole(BKJ-2,BKI+1)&&pole[BKJ-2][BKI+1]==fn) return true;           
    if (getpole(BKJ+1,BKI-1)&&pole[BKJ+1][BKI-1]==fp) return true;
    if (getpole(BKJ+1,BKI+1)&&pole[BKJ+1][BKI+1]==fp) return true;      
  }    
  if (abs(BKJ-WKJ)<=1&&abs(BKI-WKI)<=1) return true; //    
  return false;
}
//****************************
boolean getpole(signed char j,signed char i) { //         
  if (j>=0&&j<8&&i>=0&&i<8) return true; 
  return false; 
}
//****************************
void addstep(signed char j1,signed char i1,signed char j2,signed char i2,signed char type) {       
 int st=start_var+cur_var; 
 steps[st].x1=j1;
 steps[st].x2=j2;
 steps[st].y1=i1;
 steps[st].y2=i2;
 steps[st].fig1=pole[j1][i1];
 steps[st].fig2=pole[j2][i2];        
 if (type==1) { //  
  steps[st].fig2=-steps[st].fig1;        
 }
 steps[st].type=type;   
 signed char ko=-fk; //   
 if (steps[st].fig1>0) ko=fk;   
 movestep(st);  
 if (get_check(ko)) { backstep(st); return; } //     -    
 boolean che=get_check(-ko); //      
 backstep(st);
 steps[st].weight=abs(steps[st].fig2)-abs(steps[st].fig1);
 if (type>3) steps[st].weight+=fig_weight[type-2]; 
 if (endspiel&&steps[st].fig1==ko) steps[st].weight+=10; //   -   
 steps[st].check=che;
 if (che) steps[st].weight+=10;
 if (only_action) {
  if (steps[st].fig1==fp&&steps[st].x2==1||steps[st].fig1==-fp&&steps[st].x2==6) // 
   { cur_var++; return; }
  if (steps[st].fig2==0&&steps[st].type<4&&!che&&!check_on_table) return;    
 }
 
 cur_var++; 
}
//****************************
void getrowstepsw(signed char j,signed char i,signed char dj,signed char di) { //        
signed char d,j1,i1;     
   j1=j; i1=i; 
   for (d=1;d<8;d++) {    
    j1+=dj; i1+=di;
    if (getpole(j1,i1)) {      
      if (pole[j1][i1]<=0) addstep(j,i,j1,i1,0);
      if (pole[j1][i1]!=0) break;
    } else break;
   }
}
//****************************
void getrowstepsb(signed char j,signed char i,signed char dj,signed char di) { //    
signed char d,j1,i1;     
   j1=j; i1=i; 
   for (d=1;d<8;d++) {    
    j1+=dj; i1+=di;
    if (getpole(j1,i1)) {      
      if (pole[j1][i1]>=0) addstep(j,i,j1,i1,0);
      if (pole[j1][i1]!=0) break;
    } else break;
   }
}
//****************************
void getonestepw(signed char j,signed char i,signed char dj,signed char di) { //       
signed char j1,i1;  
  j1=j+dj; i1=i+di;
  if (getpole(j1,i1)) 
    if (pole[j1][i1]<=0) addstep(j,i,j1,i1,0);   
}
//****************************
void getonestepb(signed char j,signed char i,signed char dj,signed char di) { //   
signed char j1,i1;  
  j1=j+dj; i1=i+di;
  if (getpole(j1,i1)) 
    if (pole[j1][i1]>=0) addstep(j,i,j1,i1,0);   
}
//****************************
void sort_variants(int from, int to) { //     
   while (1) { 
    int mov=0;     
    for (int i=from;i<to;i++)  //      
     if (steps[i].weight<steps[i+1].weight) {    
       mov++; 
       step_type buf=steps[i];
       steps[i]=steps[i+1];
       steps[i+1]=buf;      
     }                   
    if (mov==0) break;
   }    
}
//****************************  
void load_variants(int nstep) { //       nstep
  cur_var=0;       
  if (pole[WKJ][WKI]!=fk||pole[BKJ][BKI]!=-fk) kingpositions(); 
  if (nstep%2==1) check_on_table=get_check(fk);   
   else check_on_table=get_check(-fk); //      
  for (signed char i=0;i<8;i++)
   for (signed char j=0;j<8;j++) 
    if (pole[j][i]>0&&nstep%2==1||pole[j][i]<0&&nstep%2==0) { 
     switch (pole[j][i]) { 
     case fp: //          
      if (getpole(j-1,i)&&pole[j-1][i]==0) 
        if (j!=1) addstep(j,i,j-1,i,0); else 
          for (signed char t=4;t<8;t++) addstep(1,i,0,i,t); //-...                        
      if (j==6&&pole[j-1][i]==0&&pole[j-2][i]==0) addstep(j,i,j-2,i,0);
      if (getpole(j-1,i-1)&&pole[j-1][i-1]<0) 
       if (j!=1) addstep(j,i,j-1,i-1,0); else 
          for (signed char t=4;t<8;t++) addstep(j,i,j-1,i-1,t); //-...                                      
      if (getpole(j-1,i+1)&&pole[j-1][i+1]<0) 
       if (j!=1) addstep(j,i,j-1,i+1,0); else 
         for (signed char t=4;t<8;t++) addstep(j,i,j-1,i+1,t); //-...                                      
      if (j==3&&steps[nstep-1].fig1==-fp&&steps[nstep-1].x2==3&&steps[nstep-1].x1==1) {          
          if (steps[nstep-1].y2-i==1) { //                
            addstep(j,i,j-1,i+1,1);
          } else if (steps[nstep-1].y2-i==-1) { //                 
            addstep(j,i,j-1,i-1,1);
          }
      }  
     break;
     case -fp: //                  
      if (getpole(j+1,i)&&pole[j+1][i]==0) 
        if (j!=6) addstep(j,i,j+1,i,0); else 
          for (signed char t=4;t<8;t++) addstep(j,i,j+1,i,t); //-...                                
      if (j==1&&pole[j+1][i]==0&&pole[j+2][i]==0) addstep(j,i,j+2,i,0);
      if (getpole(j+1,i-1)&&pole[j+1][i-1]>0) 
       if (j!=6) addstep(j,i,j+1,i-1,0); else
         for (signed char t=4;t<8;t++) addstep(j,i,j+1,i-1,t); //-...                                       
      if (getpole(j+1,i+1)&&pole[j+1][i+1]>0) 
       if (j!=6) addstep(j,i,j+1,i+1,0); else
        for (signed char t=4;t<8;t++) addstep(j,i,j+1,i+1,t); //-...                                       
      if (j==4&&steps[nstep-1].fig1==fp&&steps[nstep-1].x2==4&&steps[nstep-1].x1==6) {                                      
          if (steps[nstep-1].y2-i==1) { //                            
            addstep(j,i,j+1,i+1,1);
          } else if (steps[nstep-1].y2-i==-1) { //                 
            addstep(j,i,j+1,i-1,1);
          }
      }          
     break;   
     case fn: //   
      getonestepw(j,i,-2,-1);
      getonestepw(j,i,-2,1);
      getonestepw(j,i,-1,-2);
      getonestepw(j,i,-1,2);
      getonestepw(j,i,2,-1);
      getonestepw(j,i,2,1);
      getonestepw(j,i,1,-2);
      getonestepw(j,i,1,2);
      break;   
     case -fn: //          
      getonestepb(j,i,-2,-1);
      getonestepb(j,i,-2,1);
      getonestepb(j,i,-1,-2);
      getonestepb(j,i,-1,2);
      getonestepb(j,i,2,-1);
      getonestepb(j,i,2,1);
      getonestepb(j,i,1,-2);
      getonestepb(j,i,1,2);
      break;
     case fb: //   
      getrowstepsw(j,i,1,1);
      getrowstepsw(j,i,-1,-1);
      getrowstepsw(j,i,1,-1);
      getrowstepsw(j,i,-1,1);   
      break; 
     case -fb: //      
      getrowstepsb(j,i,1,1);
      getrowstepsb(j,i,-1,-1);
      getrowstepsb(j,i,1,-1);
      getrowstepsb(j,i,-1,1);   
      break;
     case fr: //      
      getrowstepsw(j,i,1,0);
      getrowstepsw(j,i,-1,0);
      getrowstepsw(j,i,0,1);
      getrowstepsw(j,i,0,-1);
      break;
     case -fr: //               
      getrowstepsb(j,i,1,0);
      getrowstepsb(j,i,-1,0);
      getrowstepsb(j,i,0,1);
      getrowstepsb(j,i,0,-1);
      break;
     case fq: // 
      getrowstepsw(j,i,1,1);
      getrowstepsw(j,i,-1,-1);
      getrowstepsw(j,i,1,-1);
      getrowstepsw(j,i,-1,1);   
      getrowstepsw(j,i,1,0);
      getrowstepsw(j,i,-1,0);
      getrowstepsw(j,i,0,1);
      getrowstepsw(j,i,0,-1);   
      break;
     case -fq: //    
      getrowstepsb(j,i,1,1);
      getrowstepsb(j,i,-1,-1);
      getrowstepsb(j,i,1,-1);
      getrowstepsb(j,i,-1,1);   
      getrowstepsb(j,i,1,0);
      getrowstepsb(j,i,-1,0);
      getrowstepsb(j,i,0,1);
      getrowstepsb(j,i,0,-1);   
      break;
     case fk: // 
      getonestepw(j,i, 1,-1); 
      getonestepw(j,i, 1, 0); 
      getonestepw(j,i, 1, 1);       
      getonestepw(j,i, 0,-1);                        
      getonestepw(j,i, 0, 1);  
      getonestepw(j,i,-1,-1); 
      getonestepw(j,i,-1, 0); 
      getonestepw(j,i,-1, 1);            
      if (!check_on_table) add_rok(j,i,nstep);
      break;       
     case -fk: //    
      getonestepb(j,i, 1,-1); 
      getonestepb(j,i, 1, 0); 
      getonestepb(j,i, 1, 1);       
      getonestepb(j,i, 0,-1);                        
      getonestepb(j,i, 0, 1);  
      getonestepb(j,i,-1,-1); 
      getonestepb(j,i,-1, 0); 
      getonestepb(j,i,-1, 1);            
      if (!check_on_table) add_rok(j,i,nstep);
      break;       
    } //switch
   } //if 

   if (nstep>cur_step) {
    for (int i=start_var;i<start_var+cur_var;i++) { //                
     for (signed char j=0;j<MAXCUTS;j++)    
      if (cuts[j].fig1==steps[i].fig1&&
       cuts[j].x1==steps[i].x1&&cuts[j].y1==steps[i].y1&&
       cuts[j].x2==steps[i].x2&&cuts[j].y2==steps[i].y2) {
        steps[i].weight+=100+cuts[j].weight;              
        break;
      }      
     if (nstep>1&&steps[nstep-1].fig2!=0)  //     -      
       if (steps[nstep-1].x2==steps[i].x2&&steps[nstep-1].y2==steps[i].y2) 
         steps[i].weight+=1000;              
    }    
   }   

   sort_variants(start_var,start_var+cur_var-1);   
        
 }
//****************************
void movestep(int nstep) {     
  pole[steps[nstep].x1][steps[nstep].y1]=0;
  pole[steps[nstep].x2][steps[nstep].y2]=steps[nstep].fig1;   
  if (steps[nstep].fig1==fk) {
   WKJ=steps[nstep].x2; WKI=steps[nstep].y2; 
  } else if (steps[nstep].fig1==-fk) {
   BKJ=steps[nstep].x2; BKI=steps[nstep].y2; 
  }
  if (steps[nstep].type==0) return; 
  if (steps[nstep].type==1)  //  
   if (steps[nstep].fig1>0)
    pole[steps[nstep].x2+1][steps[nstep].y2]=0;
   else 
    pole[steps[nstep].x2-1][steps[nstep].y2]=0; 
  else if (steps[nstep].type==2)  // 
   if (steps[nstep].fig1>0) { //     
    pole[7][4]=0; pole[7][5]=fr; pole[7][6]=fk; pole[7][7]=0; //show_board(); delay(3000);
   } else { //        
    pole[0][4]=0; pole[0][5]=-fr; pole[0][6]=-fk; pole[0][7]=0; //show_board(); delay(3000);
    }
  else if (steps[nstep].type==3)  // 
   if (steps[nstep].fig1>0) { //     
    pole[7][0]=0; pole[7][1]=0; pole[7][2]=fk; pole[7][3]=fr; pole[7][4]=0;
   } else { //
    pole[0][0]=0; pole[0][1]=0; pole[0][2]=-fk; pole[0][3]=-fr; pole[0][4]=0;    
   }  
   else if (steps[nstep].type>3)  //-....
   if (steps[nstep].fig1>0) pole[steps[nstep].x2][steps[nstep].y2]=steps[nstep].type-2;
    else pole[steps[nstep].x2][steps[nstep].y2]=2-steps[nstep].type;
}
//****************************  
void backstep(int nstep) {
  pole[steps[nstep].x1][steps[nstep].y1]=steps[nstep].fig1; 
  pole[steps[nstep].x2][steps[nstep].y2]=steps[nstep].fig2; 
  if (steps[nstep].fig1==fk) {
    WKJ=steps[nstep].x1; WKI=steps[nstep].y1; 
  } else if (steps[nstep].fig1==-fk) {
    BKJ=steps[nstep].x1; BKI=steps[nstep].y1; 
  }
  if (steps[nstep].type==0) return;
  if (steps[nstep].type==1) { //  
    pole[steps[nstep].x2][steps[nstep].y2]=0;
    if (steps[nstep].fig1>0)
     pole[steps[nstep].x2+1][steps[nstep].y2]=-fp; 
    else 
     pole[steps[nstep].x2-1][steps[nstep].y2]=fp; 
  } else if (steps[nstep].type==2)  // 
   if (steps[nstep].fig1>0) { // 
    pole[7][4]=fk; pole[7][5]=0; pole[7][6]=0; pole[7][7]=fr; 
   } else { //
    pole[0][4]=-fk; pole[0][5]=0; pole[0][6]=0; pole[0][7]=-fr; // show_board(); delay(3000);
   }
  else if (steps[nstep].type==3)  // 
   if (steps[nstep].fig1>0) { // 
    pole[7][0]=fr; pole[7][1]=0; pole[7][2]=0; pole[7][3]=0; pole[7][4]=fk;    
   } else { //
    pole[0][0]=-fr; pole[0][1]=0; pole[0][2]=0; pole[0][3]=0; pole[0][4]=-fk;
   }
     
}
//****************************
void get_wrocks(int nstep) {
  w00=true; w000=true; 
  for (int i=1;i<nstep;i++) {
   if (steps[i].fig1==fk) { w00=false; w000=false; return; }  
   if (steps[i].fig1==fr) 
    if (steps[i].x1==7&&steps[i].y1==7) w00=false;
     else if (steps[i].x1==7&&steps[i].y1==0) w000=false;
  } 
}
//****************************
void get_brocks(int nstep) {
  b00=true; b000=true; 
  for (int i=1;i<nstep;i++) {
   if (steps[i].fig1==-fk) { b00=false; b000=false; return; }  
   if (steps[i].fig1==-fr) 
    if (steps[i].x1==0&&steps[i].y1==7) b00=false;
     else if (steps[i].x1==0&&steps[i].y1==0) b000=false;
  } 
}
//****************************
void add_rok(signed char j,signed char i,int nstep) { //   
boolean che1,che2;   
 if (nstep%2==1) { //   
  if (j!=7||i!=4) return;  
  if (pole[7][5]==0&&pole[7][6]==0&&pole[7][7]==fr) { //  
    pole[7][4]=0; 
    WKI=5; che1=get_check(fk); 
    WKI=6; che2=get_check(fk); 
    WKI=4; pole[7][4]=fk; 
    get_wrocks(nstep);
    if (!che1&&!che2&&w00) addstep(7,4,7,6,2);
  }
  if (pole[7][0]==fr&&pole[7][1]==0&&pole[7][2]==0&&pole[7][3]==0) { //
    pole[7][4]=0; 
    WKI=2; che1=get_check(fk); 
    WKI=3; che2=get_check(fk); 
    WKI=4; pole[7][4]=fk; 
    get_wrocks(nstep);
    if (!che1&&!che2&&w000) addstep(7,4,7,2,3);
  }
 } else { //
  if (j!=0||i!=4) return;  
  if (pole[0][5]==0&&pole[0][6]==0&&pole[0][7]==-fr) { //    
    pole[0][4]=0;
    BKI=5; che1=get_check(-fk); 
    BKI=6; che2=get_check(-fk); 
    BKI=4; pole[0][4]=-fk; 
    get_brocks(nstep);
    if (!che1&&!che2&&b00) addstep(0,4,0,6,2);
  }
  if (pole[0][0]==-fr&&pole[0][1]==0&&pole[0][2]==0&&pole[0][3]==0) { //
    pole[0][4]=0;
    BKI=2; che1=get_check(-fk); 
    BKI=3; che2=get_check(-fk); 
    BKI=4; pole[0][4]=-fk; 
    get_brocks(nstep);
    if (!che1&&!che2&&b000) addstep(0,4,0,2,3);
  }
   
 }
}
//****************************
int addrowstepsw(signed char j,signed char i,signed char dj,signed char di,signed char dc) { //       
signed char d,j1,i1; int c=0;        
   j1=j; i1=i; 
   for (d=1;d<8;d++) {    
    j1+=dj; i1+=di;
    if (getpole(j1,i1)) {      
      if (pole[j1][i1]==0) c+=dc; 
      else if (pole[j1][i1]>0) { //           
        c+=1; break;
      } else {        
        if (cur_step>6) c+=-pole[j1][i1]; //               
        break;
      }
    } else break;
   }
   return c;
}
//****************************
int addrowstepsb(signed char j,signed char i,signed char dj,signed char di,signed char dc) { //   
signed char d,j1,i1; int c=0;    
   j1=j; i1=i; 
   for (d=1;d<8;d++) {    
    j1+=dj; i1+=di;
    if (getpole(j1,i1)) {      
      if (pole[j1][i1]==0) c-=dc; 
      else if (pole[j1][i1]<0) { //           
        c-=1; break;
      } else {        
        if (cur_step>6) c-=pole[j1][i1]; //               
        break;
      }
    } else break;
   }
   return c;
}
//****************************
int addonestepw(signed char j,signed char i,signed char dj,signed char di) { //       
signed char j1,i1;  
  j1=j+dj; i1=i+di;
  if (getpole(j1,i1)) 
    if (pole[j1][i1]==0) return 2;   
     else if (pole[j1][i1]>0) return 1;
      else return -pole[j1][i1];   
  return 0;    
}
//****************************
int addonestepb(signed char j,signed char i,signed char dj,signed char di) { //   
signed char j1,i1; 
  j1=j+dj; i1=i+di;
  if (getpole(j1,i1)) 
    if (pole[j1][i1]==0) return -2;   
     else if (pole[j1][i1]<0) return -1;
      else return -pole[j1][i1];   
  return 0;  
}
//****************************
int activity() { //      - +  
int c=0;
signed char pwj[8],pwi[8],pbj[8],pbi[8],ipw=0,ipb=0,nbw=0,nbb=0;   
  for (signed char i=0;i<8;i++)
   for (signed char j=0;j<8;j++) 
    if (pole[j][i]!=0) { 
     switch (pole[j][i]) { 
     case fp: //      
      if (getpole(j,i+1)&&pole[j][i+1]==fp) c+=2; //      
      if (getpole(j-1,i)&&pole[j-1][i]==fp) c-=20; // 
      pwj[ipw]=j; pwi[ipw]=i; ipw++;
     break;
     case -fp: //                  
      if (getpole(j,i-1)&&pole[j][i-1]==-fp) c-=2; //      
      if (getpole(j+1,i)&&pole[j+1][i]==-fp) c+=20; // 
      pbj[ipb]=j; pbi[ipb]=i; ipb++;
     break;   
     case fn: //   
      c+=addonestepw(j,i,-2,-1);
      c+=addonestepw(j,i,-2,1);
      c+=addonestepw(j,i,-1,-2);
      c+=addonestepw(j,i,-1,2);
      c+=addonestepw(j,i,2,-1);
      c+=addonestepw(j,i,2,1);
      c+=addonestepw(j,i,1,-2);
      c+=addonestepw(j,i,1,2);
      break;   
     case -fn: //          
      c+=addonestepb(j,i,-2,-1);
      c+=addonestepb(j,i,-2,1);
      c+=addonestepb(j,i,-1,-2);
      c+=addonestepb(j,i,-1,2);
      c+=addonestepb(j,i,2,-1);
      c+=addonestepb(j,i,2,1);
      c+=addonestepb(j,i,1,-2);
      c+=addonestepb(j,i,1,2);
      break;
     case fb: //   
      c+=addrowstepsw(j,i,1,1,2);  //!! 1.4
      c+=addrowstepsw(j,i,-1,-1,3);//!!
      c+=addrowstepsw(j,i,1,-1,2); //!!
      c+=addrowstepsw(j,i,-1,1,3); //!!  
      nbw++;
      break; 
     case -fb: //      
      c+=addrowstepsb(j,i,1,1,3);  //!! 1.4
      c+=addrowstepsb(j,i,-1,-1,2);//!!
      c+=addrowstepsb(j,i,1,-1,3); //!!
      c+=addrowstepsb(j,i,-1,1,2); //!!  
      nbb++;
      break;
     case fr: //      
      c+=addrowstepsw(j,i,1,0,2); // 
      c+=addrowstepsw(j,i,-1,0,2);
      c+=addrowstepsw(j,i,0,1,1);
      c+=addrowstepsw(j,i,0,-1,1);
      break;
     case -fr: //               
      c+=addrowstepsb(j,i,1,0,2); //
      c+=addrowstepsb(j,i,-1,0,2);
      c+=addrowstepsb(j,i,0,1,1);
      c+=addrowstepsb(j,i,0,-1,1);
      break;
     case fq: // 
      if (cur_step>10) {
       c+=addrowstepsw(j,i,1,1,1);
       c+=addrowstepsw(j,i,-1,-1,2);
       c+=addrowstepsw(j,i,1,-1,1);
       c+=addrowstepsw(j,i,-1,1,2);   
       c+=addrowstepsw(j,i,1,0,1);
       c+=addrowstepsw(j,i,-1,0,2);
       c+=addrowstepsw(j,i,0,1,1);
       c+=addrowstepsw(j,i,0,-1,1);   
      } 
      break;
     case -fq: //    
      if (cur_step>10) {
       c+=addrowstepsb(j,i,1,1,2);
       c+=addrowstepsb(j,i,-1,-1,1);
       c+=addrowstepsb(j,i,1,-1,2);
       c+=addrowstepsb(j,i,-1,1,1);   
       c+=addrowstepsb(j,i,1,0,2);
       c+=addrowstepsb(j,i,-1,0,1);
       c+=addrowstepsb(j,i,0,1,1);
       c+=addrowstepsb(j,i,0,-1,1);   
      } 
      break;    
    } //switch
    if (cur_step>6) {
     if (pole[j][i]>0) { //   
      if (abs(WKJ-j)<2&&abs(WKI-i)<2) c+=3;  
      if (abs(BKJ-j)<2&&abs(BKI-i)<2) c+=3;  
      if (abs(WKJ-j)<3&&abs(WKI-i)<3) c+=2;  
      if (abs(BKJ-j)<3&&abs(BKI-i)<3) c+=2;  
     } else { //   
      if (abs(WKJ-j)<2&&abs(WKI-i)<2) c-=3;  
      if (abs(BKJ-j)<2&&abs(BKI-i)<2) c-=3;  
      if (abs(WKJ-j)<3&&abs(WKI-i)<3) c-=2;  
      if (abs(BKJ-j)<3&&abs(BKI-i)<3) c-=2;  
     }    
    } 
   }    
   if (nbw>1) c+=30; // 
   if (nbb>1) c-=30;
   for (signed char w=0;w<ipw;w++) { //   
    boolean pass=1;
    for (signed char b=0;b<ipb;b++) {
      if (pwi[w]>0&&pbi[b]==pwi[w]-1&&pbj[b]<pwj[w]) pass=0; // 
      if (pbi[b]==pwi[w]&&pbj[b]<pwj[w]) pass=0;  // 
      if ( pwi[w]<7&&pbi[b]==pwi[w]+1&&pbj[b]<pwj[w])  pass=0; //       
      if (!pass) break;
    }    
    if (pass) {      
      c+=50; 
      if (!endspiel) break; //     
    }
   }
   for (signed char b=0;b<ipb;b++) { //   
    boolean pass=1;
    for (signed char w=0;w<ipw;w++) {
      if (pbi[b]>0&&pwi[w]==pbi[b]-1&&pwj[w]>pbj[b]) pass=0; // 
      if (pwi[w]==pbi[b]&&pwj[w]>pbj[b]) pass=0; // 
      if (pbi[b]<7&&pwi[w]==pbi[b]+1&&pwj[w]>pbj[b]) pass=0; //       
      if (!pass) break;
    }
    if (pass) {      
      c-=50; 
      if (!endspiel) break; //     
    }
   }      
   return c;      
}
//****************************
int evaluate(int nstep) { //   
  long ww=0, wb=0;      
  for (signed char i=0;i<8;i++)
   for (signed char j=0;j<8;j++)     
    if (pole[j][i]<0) {
     wb+=fig_weight[-pole[j][i]]+(short)pgm_read_word(&pos[-pole[j][i]-1][7-j][i]);                               
    }
    else if (pole[j][i]>0) {
     ww+=fig_weight[pole[j][i]]+(short)pgm_read_word(&pos[pole[j][i]-1][j][i]);                              
    }   
  count++; //                  
  long str=activity();   
  if (endspiel) { // 
   wb+=(short)pgm_read_word(&pos[6][7-BKJ][BKI])-(short)pgm_read_word(&pos[5][7-BKJ][BKI]);                               
   ww+=(short)pgm_read_word(&pos[6][WKJ][WKI])-(short)pgm_read_word(&pos[5][WKJ][WKI]);                                    
   if (wb<450&&ww>450) { //  -   -         
    str-=(abs(WKJ-BKJ)+abs(WKI-BKI))*30;
   } else if (ww<450&&wb>450) { // 
    str+=(abs(WKJ-BKJ)+abs(WKI-BKI))*30;
   }
  } 
  if (nstep>8) { //   
    if (steps[nstep-1].fig1==steps[nstep-5].fig1&&steps[nstep-2].fig1==steps[nstep-6].fig1&&
     steps[nstep-3].fig1==steps[nstep-7].fig1&&steps[nstep-4].fig1==steps[nstep-8].fig1)
      if (steps[nstep-1].x1==steps[nstep-5].x1&&steps[nstep-2].x1==steps[nstep-6].x1&&
       steps[nstep-3].x1==steps[nstep-7].x1&&steps[nstep-4].x1==steps[nstep-8].x1)
        if (steps[nstep-1].x2==steps[nstep-5].x2&&steps[nstep-2].x2==steps[nstep-6].x2&&
         steps[nstep-3].x2==steps[nstep-7].x2&&steps[nstep-4].x2==steps[nstep-8].x2)
          if (steps[nstep-1].y1==steps[nstep-5].y1&&steps[nstep-2].y1==steps[nstep-6].y1&&
           steps[nstep-3].y1==steps[nstep-7].y1&&steps[nstep-4].y1==steps[nstep-8].y1)
            if (steps[nstep-1].y2==steps[nstep-5].y2&&steps[nstep-2].y2==steps[nstep-6].y2&&
             steps[nstep-3].y2==steps[nstep-7].y2&&steps[nstep-4].y2==steps[nstep-8].y2)
               { 
                //Serial.println(F(" Draw - 3 repeat"));
                return 0;   
               }   
  }
  if (nstep%2==1) return 5000*(ww-wb)/(ww+wb+2000)+str; else return 5000*(wb-ww)/(ww+wb+2000)-str;    
}
//****************************  
void add_cut(int ind) {// ind       
  int minbeta=30000, minindex=MAXCUTS-1;   
  for (signed char i=0;i<MAXCUTS;i++) {   
   if (cuts[i].weight==0) { minindex=i; break; }//  
   if (cuts[i].fig1==steps[ind].fig1&&
       cuts[i].x1==steps[ind].x1&&cuts[i].y1==steps[ind].y1&&
       cuts[i].x2==steps[ind].x2&&cuts[i].y2==steps[ind].y2) {
       cuts[i].weight++; return; // -    1
   }     
   if (cuts[i].weight<minbeta) { //   
    minbeta=cuts[i].weight; 
    minindex=i;
   }      
  }
  cuts[minindex]=steps[ind];
  cuts[minindex].weight=1; //1 
}
//****************************  
int quiescence(int start, int nstep, int alpha, int beta ) {    
    if (nstep-cur_step>=LIMDEPTH||start>MAXSTEPS-100) return evaluate(nstep);                
    if (!solving&&progress==0) return -5000;                
    int score=-20000;           
    start_var=start; 
    only_action=true;   
    load_variants(nstep);    
    if (!check_on_table) {
     int stand_pat = evaluate(nstep);
     if (stand_pat >= score) score=stand_pat; 
     if (score>alpha) alpha=score;
     if (alpha>=beta&&isbeta) return alpha;            
    }                     
    if (cur_var==0) { 
      if (check_on_table) {      
       if (TRACE) Serial.println(F("checkmate?"));                        
       return -10000+nstep-cur_step;                     
     } else return evaluate(nstep);
    }
    int j=start+cur_var;      
    for (int i=start;i<j;i++) { //            
      if (TRACE) { //*****
       for (int u=0;u<nstep-cur_step;u++) Serial.print(F("   .   "));      
       Serial.println(str_step(i)); 
      }      
      movestep(i);            
      steps[nstep]=steps[i];              
      int tmp=-quiescence(j+1,nstep+1,-beta,-alpha);            
      backstep(i);              
      if (tmp>score) score=tmp;
      if (score>alpha) alpha=score;
      if (alpha>=beta&&isbeta)   {               
         add_cut(nstep);         
         return alpha;   
      }                
      gui();                              
    }    
    return score;
}
//****************************  
int alphaBeta(int start, int nstep, int alpha, int beta, int depthleft) {
//start -            
//nstep -    
int score=-20000,best;
   if( depthleft==0) return quiescence(start,nstep,alpha,beta) ;      
   if (start>MAXSTEPS-100) return evaluate(nstep);              
   start_var=start; 
   only_action=false;         
   if (nstep!=cur_step) load_variants(nstep);     
   if (cur_var==0) { 
      if (check_on_table) {
       if (TRACE) Serial.println(F("checkmate!"));                 
       return -10000+nstep-cur_step;              
      } 
     return 0;
   }    
   int j=start+cur_var;     
   best=start;   
   for (int i=start;i<j;i++) { //                  
      if (nstep==cur_step) {         
        if (!hidden) {     
         Serial.print(str_step(i)); Serial.print("  ");
         Serial.print(i-start+1); Serial.print("/"); Serial.print(j-start);                        
        } 
        if (steps[i].weight<-9000) { Serial.println(F(" checkmate")); continue; }
        if (steps[i].fig2!=0||steps[i].check||(alpha<-100&&isbeta)) 
        // , ,     -100    
         { LIMDEPTH=MAXDEPTH+2; if (!hidden) Serial.print(F("+2")); } else LIMDEPTH=MAXDEPTH; 
      } else {
        if (TRACE) { //*****
         for (int u=0;u<nstep-cur_step;u++) Serial.print(F("       "));      
         Serial.println(str_step(i));
        } 
      }                  
      movestep(i);      
      steps[nstep]=steps[i];        
      int tmp=-alphaBeta(j+1,nstep+1,-beta,-alpha,depthleft-1);            
      backstep(i);
      steps[i].weight=tmp;
      if (tmp>score) score=tmp;       
      if (score>alpha) {
        alpha=score;
        if (nstep>cur_step) add_cut(nstep); //           
        if (TRACE) { Serial.print(F("ALPHA+:")); Serial.println(score); }        
        best=i;         
        if (nstep==cur_step) {
         steps[0]=steps[best];           
         if (!hidden) Serial.print(F(" BEST")); 
        }
      }
      if (alpha>=beta&&isbeta)   {        
       if (nstep>cur_step) add_cut(nstep); //                              
       if (TRACE) { Serial.print(F("BETA CUT:"));  Serial.println(score); }
       return alpha;            
      }   
      if (nstep==cur_step) {         
        if (!hidden) { Serial.print(F("        ")); Serial.println(tmp);  }      
        progress=100*(i-start+1)/(j-start);      
        if (alpha==9999||alpha==-5000) break;                             
        if (!solving) {
         if (alpha>startweight&&cur_level>2) break;
          else { //      -      +50%           
           if (cur_level>1&&100*(millis()-starttime)/(limittime-starttime)>240-limit*20) break;           
         }  
        }                   
      }       
      if (nstep==cur_step+1&&!solving&&progress==0) break;        
      gui();                                    
   }
   if (nstep==cur_step) { steps[nstep]=steps[best]; steps[0]=steps[best]; }                         
   return score;
}
//****************************  
void kingpositions() { 
 for (signed char i=0;i<8;i++) // 
  for (signed char j=0;j<8;j++)     
   if (pole[j][i]==fk) {
      WKJ=j; WKI=i; 
   } else if (pole[j][i]==-fk) {
      BKJ=j; BKI=i; 
   }    
}
//****************************  
int get_endspiel() { //   
  int weight=0;  
  for (signed char i=0;i<8;i++)
   for (signed char j=0;j<8;j++)     
    if (pole[j][i]<0) 
     weight+=fig_weight[-pole[j][i]];                               
    else if (pole[j][i]>0) 
     weight+=fig_weight[pole[j][i]]; //   8000
  if (weight<3500) endspiel=true; else endspiel=false;  
  return weight;
}
//****************************  
boolean is_drawn() { //   
  boolean drawn=false;
  int cn=0,cbw=0,cbb=0,co=0,cb=0,cw=0;
  for (signed char i=0;i<8;i++)
   for (signed char j=0;j<8;j++)   {  
    if (abs(pole[j][i])==1) co++;  
    if (abs(pole[j][i])>3&&abs(pole[j][i])<6) co++; // , ,   
    if (abs(pole[j][i])==6) continue;  // 
    if (abs(pole[j][i])==2) cn++; // 
    if (abs(pole[j][i])==3&&(i+j+2)%2==0) cbb++; //  
    if (abs(pole[j][i])==3&&(i+j+2)%2==1) cbw++; //   
    if (pole[j][i]==3) cw++; //     
    if (pole[j][i]==-3) cb++; //     
  }
  if (cn==1&&co+cbb+cbw==0) drawn=true;  // 
  if (cbb+cbw==1&&co+cn==0) drawn=true;  // 
  if (co+cn+cbb==0||co+cn+cbw==0) drawn=true; //    
  if (co+cn==0&&cb==1&&cw==1) drawn=true; //    
  if (drawn) return drawn;
  int rep=1;
  for (int s=cur_step-1; s>0; s--) {
    if (steps[s].fig1==0) continue;
    backstep(s); 
    boolean eq=true;    
    for (signed char i=0;i<8;i++)
     for (signed char j=0;j<8;j++) 
      if (pole[j][i]!=pole0[j][i]) 
       { eq=false; break; }
    if (eq) rep++;
    if (rep>2) break;    
  }  
  if (rep>1) { Serial.print(rep); Serial.println(" repetitions"); }
  for (signed char i=0;i<8;i++)
    for (signed char j=0;j<8;j++) pole[j][i]=pole0[j][i];   //          
  if (rep>2) drawn=true;
  return drawn;
}
//****************************  
int solve_step() { 
const int LMIN[6]={2,3,4,5,6,7};  
const int LMAX[6]={4,6,8,10,12,14};
boolean check_on; 
 if (!hidden) {
  M5.Lcd.fillRect(240,166,80,20,CBLACK);             
  M5.Lcd.drawFastHLine(10,237,220,CDARK);   
 }   
 starttime=millis();    
 isstatus=1; 
 limittime=starttime+limits[limit]*1000; //       
 for (signed char i=0;i<8;i++)
    for (signed char j=0;j<8;j++) pole0[j][i]=pole[j][i];   //         
    
 isbeta=true;
 if (hidden) isbeta=false;  
 else if (cur_step<5) { //   FEN 
  isbeta=false;
  for (int i=cur_step-1;i>0;i--) 
   if (steps[i].fig1!=0) backstep(i);
  for (signed char i=0;i<8;i++)
    for (signed char j=0;j<8;j++) 
     if (polestart[j][i]!=pole[j][i]) { isbeta=true; break; }       
  for (signed char i=0;i<8;i++)
    for (signed char j=0;j<8;j++) pole[j][i]=pole0[j][i];   //          
 }
 Serial.print("isbeta="); Serial.println(isbeta);
    
 lastbest.fig1=0;    
 kingpositions(); 
 int wei=get_endspiel();     
 
 count=0; 
 startweight=evaluate(cur_step);
 if (!hidden) {
  Serial.println("");
  Serial.println(F("---------------"));
  if (endspiel) { Serial.print(F("Endspiel: ")); Serial.println(wei); }   
  if (cur_step%2==1) Serial.print(F("WHITE, ")); else Serial.print(F("BLACK, "));  
  Serial.print(F("start Score= ")); Serial.println(startweight);
 } 
 start_var=cur_step+21;
 only_action=false;     
 lastbest.fig1=0;
 steps[0].fig1=0;
 load_variants(cur_step);       
 check_on=check_on_table; 
 if (cur_var==0||is_drawn()) {  
  beep(500);
  M5.Lcd.drawFastHLine(10,237,220,CBLACK);   
  M5.Lcd.drawFastHLine(10,239,220,CBLACK);   
  isstatus=0;
  solving=false;  
  if (check_on_table) return -9999; else return 8999;
 }
 if (cur_var==1) { //  1
  M5.Lcd.drawFastHLine(10,237,220,CBLACK);   
  M5.Lcd.drawFastHLine(10,239,220,CBLACK);   
  isstatus=0;
  solving=false;  
  steps[cur_step]=steps[cur_step+21];
  return startweight; 
 }          
 int vars=cur_var;   
 int ALPHA=-20000; 
 int BETA=20000;
 int score; 
 solving=true;  
 int l=0;
 for (signed char i=0;i<MAXCUTS;i++) { cuts[i].weight=0; cuts[i].fig1=0; } //   
 for (int i=cur_step+21;i<cur_step+21+vars;i++) {  //   
  movestep(i);
  steps[i].weight=evaluate(cur_step);
  if (steps[i].fig2!=0) steps[i].weight-=steps[i].fig1;
  backstep(i);
 } 
 while (l<6) {
  cur_level=l+1;  
  progress=0;
  M5.Lcd.drawFastHLine(10,239,220,CDARK);  
  MINDEPTH=LMIN[l];  
  MAXDEPTH=LMAX[l];            
  if (!hidden) {
   if (l>0) Serial.println(""); Serial.print(F("******* LEVEL=")); Serial.print(l+1);   
   Serial.print(" "); Serial.print(MINDEPTH); Serial.print("-"); Serial.print(MAXDEPTH);     
   Serial.print("  "); Serial.print((millis()-starttime)/1000.,1); Serial.println("s");                                            
  } 
  sort_variants(cur_step+21,cur_step+20+vars);  //            
  cur_var=vars;
  check_on_table=check_on;
  for (int i=cur_step+21;i<cur_step+21+vars;i++) steps[i].weight=-8000; //// 
  score=alphaBeta(cur_step+21,cur_step,ALPHA,BETA,MINDEPTH);  
  if (score>9996) break;   
  if (score>9000&&limit<2) break;  
  if (100*(millis()-starttime)/(limittime-starttime)>75-l*8) break;          
  if (!solving||!isbeta||hidden) break;              
  //if (hidden||cur_step<5) break;
  l++;     
 } //while l    
 if (score<-9000) {   
   if (!hidden) Serial.println(F("GIVE UP!")); 
 } else {
     int ran=random(5,10);   ////           
  while (ran>0&&cur_step<5&&!isbeta) {   
   for (int i=cur_step+21;i<cur_step+21+vars;i++) 
    if (steps[i].weight>=score-10) {
     ran--;     
     if (ran==0) {
      if (millis()%2==1) 
       if (steps[cur_step].x1!=steps[i].x1||steps[cur_step].x2!=steps[i].x2||  
           steps[cur_step].y1!=steps[i].y1||steps[cur_step].y2!=steps[i].y2) {
         steps[cur_step]=steps[i];                
         if (!hidden) Serial.println(F("Best step replaced!"));
         break; 
       }       
     }
    }     
  }                       ////  
  if (!hidden) { Serial.print(F("STEP=")); Serial.println(str_step(cur_step)); } 
  if (score>9000) {   
   if (!hidden) Serial.print(F("CHECKMATE ")); 
   if (score<9999) {
     if (!hidden) {Serial.print(F("in ")); Serial.print((9999-score)/2+1); Serial.print(F(" steps")); }       
   } else steps[cur_step].check=2;
   if (!hidden) Serial.println("");     
  } 
 }
 M5.Lcd.drawFastHLine(10,237,220,CBLACK);   
 M5.Lcd.drawFastHLine(10,239,220,CBLACK);  
 progress=0;  
 solving=0; 
 isstatus=0;
 endtime=millis();
 return score;
 
 
}
//****************************  
