//Screen Pixels 320x480
#include <Arduino.h>
#include <TFT_eSPI.h>
#include <SPI.h>
#include "time.h"
#include <RtcDS3231.h>
#include <SPIFFS.h>
#include <Wire.h> 

#define PUL_1 26
#define DIR_1 16
#define PUL_2 14
#define DIR_2 16
#define PUL_3 22
#define DIR_3 16
#define EndStop_1 13
#define EndStop_2 25
#define EndStop_3 32
#define RtcSquareWavePin 35 
#define RtcSquareWaveInterrupt 4
#define DAT 21
#define CLK 17
#define buzzer_Pin 12
#define countof(a) (sizeof(a) / sizeof(a[0]))

volatile int interruptCount = 0;
volatile bool interruptFlag = false;
int count_1 = 0;
int count_2 = 0;
int count_3 = 0;

int homing_count_1 = 70;
int homing_count_2 = 230;
int homing_count_3 = 230;
bool homing_flag_1 = 0; bool homing_flag_2 = 0; bool homing_flag_3 = 0;
bool sang_flag = 0;
bool trua_flag = 0;
bool toi_flag = 0;
bool gio_flag = 0;
bool phut_flag = 0;
bool gio_done = 0;
bool phut_done = 0;
bool gio_sang_flag = 0; bool gio_trua_flag = 0; bool gio_toi_flag = 0;
bool phut_sang_flag = 0; bool phut_trua_flag = 0; bool phut_toi_flag = 0;
bool noMorning = 0; bool noNoon = 0; bool noNight = 0;
int drinking_days;
int gio_sang = 0; int gio_trua = 0; int gio_toi = 0;
int phut_sang = 0; int phut_trua = 0; int phut_toi = 0;
int morningTime; int noonTime; int nightTime;
bool morningFlag = 0; bool noonFlag = 0; bool nightFlag = 0;
int lastSecond, lastMinute, lastHour, lastYear, lastDay, lastMonth;

void ISR_ATTR interruptServiceRoutine()
{
    // since this interrupted any other running code,
    // don't do anything that takes long and especially avoid
    // any communications calls within this routine
    interruptCount++;
    interruptFlag = true;
    
}
RtcDS3231<TwoWire> Rtc(Wire);
TFT_eSPI tft = TFT_eSPI();
uint16_t calData[5] = {340, 3532, 278, 3416, 7};


void homing(int PUL, int DIR, int EndStop, int *count, int homing_count, int homing_flag)
{ 
  digitalWrite(DIR, LOW);
  while(1){
    
    delayMicroseconds(500);
    digitalWrite(PUL, HIGH);
    delayMicroseconds(1000);
    digitalWrite(PUL, LOW);
    delayMicroseconds(1000);
    if(digitalRead(EndStop) == LOW)
    {
      Serial.println("EndStop");
      digitalWrite(DIR, HIGH);
      for(int i = 0; i <= homing_count; i++)
      {
        
        delayMicroseconds(500);
        digitalWrite(PUL, HIGH);
        delayMicroseconds(300);
        digitalWrite(PUL, LOW);
        delayMicroseconds(500);
      }
      *count = 0;
      homing_flag = 1;
      delay(500);
      break;
    }
  }
}

void move_one_space(int PUL, int DIR, int *count)
{
  digitalWrite(DIR, HIGH);
  if((*count) < 15)
  {
    for(int k = 0; k <= 199; k++)
      {
        
        delayMicroseconds(500);
        digitalWrite(PUL, HIGH);
        delayMicroseconds(300);
        digitalWrite(PUL, LOW);
        delayMicroseconds(500);
      }
  }
  (*count)++;
}

void printDateTime(const RtcDateTime& dt)
{
    char datestring[26];
    tft.setCursor(0,0);

    snprintf_P(datestring, 
            countof(datestring),
            PSTR("%02u/%02u/%04u      %02u:%02u:%02u"),
            dt.Month(),
            dt.Day(),
            dt.Year(),
            dt.Hour(),
            dt.Minute(),
            dt.Second() );

    if(lastSecond != dt.Second())
    {
      int initialBoxWidth = tft.textWidth("88/88/8888      88:88:");
      int BoxWidth = tft.textWidth("88:");
      tft.fillRect(initialBoxWidth, 0,BoxWidth, 35, TFT_BLACK);
      
    }
    if(lastMinute != dt.Minute())
    {
      int initialBoxWidth = tft.textWidth("88/88/8888      88:");
      int BoxWidth = tft.textWidth("88:");
      tft.fillRect(initialBoxWidth, 0,BoxWidth, 35, TFT_BLACK);
      
    }
    if(lastHour != dt.Hour())
    {
      int initialBoxWidth = tft.textWidth("88/88/8888      ");
      int BoxWidth = tft.textWidth("88:");
      tft.fillRect(initialBoxWidth, 0,BoxWidth, 35, TFT_BLACK);
      
    }
    if(lastYear != dt.Year())
    {
      int initialBoxWidth = tft.textWidth("88/88/");
      int BoxWidth = tft.textWidth("8888/");
      tft.fillRect(initialBoxWidth, 0,BoxWidth, 35, TFT_BLACK);
      
    }
    if(lastMonth != dt.Month())
    {
      int initialBoxWidth = tft.textWidth("88/");
      int BoxWidth = tft.textWidth("88/");
      tft.fillRect(initialBoxWidth, 0,BoxWidth, 35, TFT_BLACK);
      
    }
    if(lastDay != dt.Day())
    {
      
      int BoxWidth = tft.textWidth("88/");
      tft.fillRect(0, 0,BoxWidth, 35, TFT_BLACK);
      
    }
    tft.print(datestring);
    lastSecond = dt.Second();
    lastMinute = dt.Minute();
    lastHour = dt.Hour();
    lastYear = dt.Year();
    lastDay = dt.Day();
    lastMonth = dt.Month();
    
    
}
void printTime()
{
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  RtcDateTime now = Rtc.GetDateTime();
  
  printDateTime(now);
}
void keyboard_Popup_Stage0();
void Stage0_UI()
{
  tft.fillScreen(TFT_BLACK);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.setTextDatum(MC_DATUM);
  tft.drawString("Số Ngày Uống Thuốc", 480/2, 80); 
  tft.drawString("(Tối Đa 15 Ngày)", 480/2, 110);
  
  tft.drawRoundRect(480/2 - 25, 320/2 - 10, 50, 50, 12, TFT_WHITE);
  uint16_t n, m;
  while(1)
  {
    printTime();
    if(tft.getTouch(&n, &m))
    {
      tft.fillRoundRect(480/2 - 25, 320/2 - 10 , 50, 50, 12, TFT_GREEN);
      keyboard_Popup_Stage0();
      Serial.print("Drinking Days:  ");
      Serial.println(drinking_days);
      
      break;
    }
  }

}
void Stage1_UI()
{
  
  tft.fillScreen(TFT_BLACK);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.setTextDatum(MC_DATUM);

  tft.drawRoundRect(90, 50, 300, 80, 12, TFT_WHITE);
  tft.drawString("Sáng", 90 + 150, 50 + 40);

  tft.drawRoundRect(90, 140, 300, 80, 12, TFT_WHITE);
  tft.drawString("Trưa", 90 + 150, 140 + 40);

  tft.drawRoundRect(90, 230, 300, 80, 12, TFT_WHITE);
  tft.drawString("Tối", 90 + 150, 230 + 40);

  
}

void check_TimeOfDay(int value)
{
  if(sang_flag == 1 && gio_flag == 1)
  {
    gio_sang = value;
    gio_sang_flag = 1;
  }
  else if(sang_flag == 1 && phut_flag == 1)
  {
    phut_sang = value;
    phut_sang_flag = 1;
  }
  else if(trua_flag == 1 && gio_flag == 1)
  {
    gio_trua = value;
    gio_trua_flag = 1;
  }
  else if(trua_flag == 1 && phut_flag == 1)
  {
    phut_trua = value;
    phut_trua_flag = 1;
  }
  else if(toi_flag == 1 && gio_flag == 1)
  {
    gio_toi = value;
    gio_toi_flag = 1;
  }
  else if(toi_flag == 1 && phut_flag == 1)
  {
    phut_toi = value;
    phut_toi_flag = 1;
  }
}
void printDigit_in_Stage2_UI(int digit, int current_digit)
{
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.setTextDatum(MC_DATUM);
  tft.drawString(String(digit), 480/2 - 14 + (current_digit * 28), 250 - 21);

}
void keyboard_Popup_Stage0()
{
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.fillRect(0, 210, 480, 110, TFT_BLACK);
  uint16_t a, b;
  int currentInput = 0;
  for(int i = 0; i < 10; i++)
        {
          tft.drawRect(i * 42 + 1, 250, 42, 42, TFT_WHITE);
          tft.drawString(String(i), i*42 + 42/2, 250+42/2);
        }
        tft.drawRect(42*10 + 1, 250, 59, 42, TFT_WHITE);
        tft.drawString("Xóa", 10*42 + 60/2, 250+42/2);
        tft.drawRect(1, 250 - 42, 478, 42, TFT_WHITE);
        tft.drawRect(400, 250 - 42, 479, 42, TFT_WHITE);
        tft.drawString("Nhập", 440, 250-42/2);
        int currentDigit = 0;
        while(1)
        {
          printTime();
          if (tft.getTouch(&a, &b))
          {
            if((a > 0 && a < 42 && b > 250 && b < 250 + 42))
            {
              tft.fillRect(2, 251, 40, 40, TFT_GREEN);
              delay(50);
              tft.fillRect(2, 251, 40, 40, TFT_BLACK);
              tft.drawString("0", 0*42 + 42/2, 250+42/2);
              if(currentDigit >= 2)
              {
                currentDigit = 2;
              }
              else
              {
                printDigit_in_Stage2_UI(0, currentDigit);
                currentInput = currentInput * 10 + 0;
                currentDigit++;
              }
              
            }
            else if((a > 42 && a < 2*42 && b > 250 && b < 250 + 42))
            {
              tft.fillRect(44, 251, 40, 40, TFT_GREEN);
              delay(50);
              tft.fillRect(44, 251, 40, 40, TFT_BLACK);
              tft.drawString("1", 1*42 + 42/2, 250+42/2);
              if(currentDigit >= 2)
              {
                currentDigit = 2;
              }
              else
              {
                printDigit_in_Stage2_UI(1, currentDigit);
                currentInput = currentInput * 10 + 1;
                currentDigit++;
              }
            }
            else if((a > 2*42 && a < 3*42 && b > 250 && b < 250 + 42))
            {
              tft.fillRect(2*42+2, 251, 40, 40, TFT_GREEN);
              delay(50);
              tft.fillRect(2*42+2, 251, 40, 40, TFT_BLACK);
              tft.drawString("2", 2*42 + 42/2, 250+42/2);
              if(currentDigit >= 2)
              {
                currentDigit = 2;
              }
              else
              {
                printDigit_in_Stage2_UI(2, currentDigit);
                currentInput = currentInput * 10 + 2;
                currentDigit++;
              }
            }
            else if((a > 3*42 && a < 4*42 && b > 250 && b < 250 + 42))
            {
              tft.fillRect(3*42+2, 251, 40, 40, TFT_GREEN);
              delay(50);
              tft.fillRect(3*42+2, 251, 40, 40, TFT_BLACK);
              tft.drawString("3", 3*42 + 42/2, 250+42/2);
              if(currentDigit >= 2)
              {
                currentDigit = 2;
              }
              else
              {
                printDigit_in_Stage2_UI(3, currentDigit);
                currentInput = currentInput * 10 + 3;
                currentDigit++;
              }
            }
            else if((a > 4*42 && a < 5*42 && b > 250 && b < 250 + 42))
            {
              tft.fillRect(4*42+2, 251, 40, 40, TFT_GREEN);
              delay(50);
              tft.fillRect(4*42+2, 251, 40, 40, TFT_BLACK);
              tft.drawString("4", 4*42 + 42/2, 250+42/2);
              if(currentDigit >= 2)
              {
                currentDigit = 2;
              }
              else
              {
                printDigit_in_Stage2_UI(4, currentDigit);
                currentInput = currentInput * 10 + 4;
                currentDigit++;
              }
            }
            else if((a > 5*42 && a < 6*42 && b > 250 && b < 250 + 42))
            {
              tft.fillRect(5*42+2, 251, 40, 40, TFT_GREEN);
              delay(50);
              tft.fillRect(5*42+2, 251, 40, 40, TFT_BLACK);
              tft.drawString("5", 5*42 + 42/2, 250+42/2);
              if(currentDigit >= 2)
              {
                currentDigit = 2;
              }
              else
              {
                printDigit_in_Stage2_UI(5, currentDigit);
                currentInput = currentInput * 10 + 5;
                currentDigit++;
              }
            }
            else if((a > 6*42 && a < 7*42 && b > 250 && b < 250 + 42))
            {
              tft.fillRect(6*42+2, 251, 40, 40, TFT_GREEN);
              delay(50);
              tft.fillRect(6*42+2, 251, 40, 40, TFT_BLACK);
              tft.drawString("6", 6*42 + 42/2, 250+42/2);
              if(currentDigit >= 2)
              {
                currentDigit = 2;
              }
              else
              {
                printDigit_in_Stage2_UI(6, currentDigit);
                currentInput = currentInput * 10 + 6;
                currentDigit++;
              }
            }
            else if((a > 7*42 && a < 8*42 && b > 250 && b < 250 + 42))
            {
              tft.fillRect(7*42+2, 251, 40, 40, TFT_GREEN);
              delay(50);
              tft.fillRect(7*42+2, 251, 40, 40, TFT_BLACK);
              tft.drawString("7", 7*42 + 42/2, 250+42/2);
              if(currentDigit >= 2)
              {
                currentDigit = 2;
              }
              else
              {
                printDigit_in_Stage2_UI(7, currentDigit);
                currentInput = currentInput * 10 + 7;
                currentDigit++;
              }
            }
            else if((a > 8*42 && a < 9*42 && b > 250 && b < 250 + 42))
            {
              tft.fillRect(8*42+2, 251, 40, 40, TFT_GREEN);
              delay(50);
              tft.fillRect(8*42+2, 251, 40, 40, TFT_BLACK);
              tft.drawString("8", 8*42 + 42/2, 250+42/2);
              if(currentDigit >= 2)
              {
                currentDigit = 2;
              }
              else
              {
                printDigit_in_Stage2_UI(8, currentDigit);
                currentInput = currentInput * 10 + 8;
                currentDigit++;
              }
            }
            else if((a > 9*42 && a < 10*42 && b > 250 && b < 250 + 42))
            {
              tft.fillRect(9*42+2, 251, 40, 40, TFT_GREEN);
              delay(50);
              tft.fillRect(9*42+2, 251, 40, 40, TFT_BLACK);
              tft.drawString("9", 9*42 + 42/2, 250+42/2);
              if(currentDigit >= 2)
              {
                currentDigit = 2;
              }
              else
              {
                printDigit_in_Stage2_UI(9, currentDigit);
                currentInput = currentInput * 10 + 9;
                currentDigit++;
              }
            }
            else if((a > 10*42 && a < 480 && b > 250 && b < 250 + 42))
            {
              tft.fillRect(10*42+2, 251, 56, 40, TFT_GREEN);
              delay(50);
              tft.fillRect(10*42+2, 251, 56, 40, TFT_BLACK);
              tft.drawString("Xóa", 10*42 + 60/2, 250+42/2);
              tft.fillRect( 480/2 - 28 + ((currentDigit - 1) * 28), 250 - 41, 28, 39, TFT_BLACK);
              if(currentDigit > 0)
              {
                currentDigit--;
                currentInput = currentInput / 10;
              }
              else
              {
                currentDigit = 0;
              }
            }
            else if((a > 400 && a < 480 && b > 250 - 42 && b < 250))
            {
              
              tft.fillRect(401, 250 - 42 + 1, 78, 40, TFT_GREEN);
              delay(50);
              tft.fillRect(401, 250 - 42 + 1, 78, 40, TFT_BLACK);
              tft.drawString("Nhập", 440, 250-42/2);
              if(currentInput > 15)
              {
                drinking_days = 0;
                tft.setTextColor(TFT_RED, TFT_BLACK);
                tft.drawString("*Số Ngày Không Hợp Lệ*", 480/2, 140);
                keyboard_Popup_Stage0();
                break;
              }
              tft.setTextColor(TFT_BLACK, TFT_BLACK);
              tft.drawString("*Số Ngày Không Hợp Lệ*", 480/2, 140);
              tft.fillRoundRect(480/2 - 25, 320/2 - 25, 50, 50, 12, TFT_BLACK);
              drinking_days = currentInput;
              break;
            }
          }
        }
}
void keyboard_Popup_Stage2()
{
  tft.setTextColor(TFT_WHITE,TFT_BLACK);
  tft.fillRect(0, 250 - 42, 480, 320 - (250-42), TFT_BLACK);
  uint16_t a, b;
  int currentInput = 0;
  for(int i = 0; i < 10; i++)
        {
          tft.drawRect(i * 42 + 1, 250, 42, 42, TFT_WHITE);
          tft.drawString(String(i), i*42 + 42/2, 250+42/2);
        }
        tft.drawRect(42*10 + 1, 250, 59, 42, TFT_WHITE);
        tft.drawString("Xóa", 10*42 + 60/2, 250+42/2);
        tft.drawRect(1, 250 - 42, 478, 42, TFT_WHITE);
        tft.drawRect(400, 250 - 42, 479, 42, TFT_WHITE);
        tft.drawString("Nhập", 440, 250-42/2);
        int currentDigit = 0;
        while(1)
        {
          printTime();
          if (tft.getTouch(&a, &b))
          {
            if((a > 0 && a < 42 && b > 250 && b < 250 + 42))
            {
              tft.fillRect(2, 251, 40, 40, TFT_GREEN);
              delay(50);
              tft.fillRect(2, 251, 40, 40, TFT_BLACK);
              tft.drawString("0", 0*42 + 42/2, 250+42/2);
              if(currentDigit >= 2)
              {
                currentDigit = 2;
              }
              else
              {
                printDigit_in_Stage2_UI(0, currentDigit);
                currentInput = currentInput * 10 + 0;
                currentDigit++;
              }
              
            }
            else if((a > 42 && a < 2*42 && b > 250 && b < 250 + 42))
            {
              tft.fillRect(44, 251, 40, 40, TFT_GREEN);
              delay(50);
              tft.fillRect(44, 251, 40, 40, TFT_BLACK);
              tft.drawString("1", 1*42 + 42/2, 250+42/2);
              if(currentDigit >= 2)
              {
                currentDigit = 2;
              }
              else
              {
                printDigit_in_Stage2_UI(1, currentDigit);
                currentInput = currentInput * 10 + 1;
                currentDigit++;
              }
            }
            else if((a > 2*42 && a < 3*42 && b > 250 && b < 250 + 42))
            {
              tft.fillRect(2*42+2, 251, 40, 40, TFT_GREEN);
              delay(50);
              tft.fillRect(2*42+2, 251, 40, 40, TFT_BLACK);
              tft.drawString("2", 2*42 + 42/2, 250+42/2);
              if(currentDigit >= 2)
              {
                currentDigit = 2;
              }
              else
              {
                printDigit_in_Stage2_UI(2, currentDigit);
                currentInput = currentInput * 10 + 2;
                currentDigit++;
              }
            }
            else if((a > 3*42 && a < 4*42 && b > 250 && b < 250 + 42))
            {
              tft.fillRect(3*42+2, 251, 40, 40, TFT_GREEN);
              delay(50);
              tft.fillRect(3*42+2, 251, 40, 40, TFT_BLACK);
              tft.drawString("3", 3*42 + 42/2, 250+42/2);
              if(currentDigit >= 2)
              {
                currentDigit = 2;
              }
              else
              {
                printDigit_in_Stage2_UI(3, currentDigit);
                currentInput = currentInput * 10 + 3;
                currentDigit++;
              }
            }
            else if((a > 4*42 && a < 5*42 && b > 250 && b < 250 + 42))
            {
              tft.fillRect(4*42+2, 251, 40, 40, TFT_GREEN);
              delay(50);
              tft.fillRect(4*42+2, 251, 40, 40, TFT_BLACK);
              tft.drawString("4", 4*42 + 42/2, 250+42/2);
              if(currentDigit >= 2)
              {
                currentDigit = 2;
              }
              else
              {
                printDigit_in_Stage2_UI(4, currentDigit);
                currentInput = currentInput * 10 + 4;
                currentDigit++;
              }
            }
            else if((a > 5*42 && a < 6*42 && b > 250 && b < 250 + 42))
            {
              tft.fillRect(5*42+2, 251, 40, 40, TFT_GREEN);
              delay(50);
              tft.fillRect(5*42+2, 251, 40, 40, TFT_BLACK);
              tft.drawString("5", 5*42 + 42/2, 250+42/2);
              if(currentDigit >= 2)
              {
                currentDigit = 2;
              }
              else
              {
                printDigit_in_Stage2_UI(5, currentDigit);
                currentInput = currentInput * 10 + 5;
                currentDigit++;
              }
            }
            else if((a > 6*42 && a < 7*42 && b > 250 && b < 250 + 42))
            {
              tft.fillRect(6*42+2, 251, 40, 40, TFT_GREEN);
              delay(50);
              tft.fillRect(6*42+2, 251, 40, 40, TFT_BLACK);
              tft.drawString("6", 6*42 + 42/2, 250+42/2);
              if(currentDigit >= 2)
              {
                currentDigit = 2;
              }
              else
              {
                printDigit_in_Stage2_UI(6, currentDigit);
                currentInput = currentInput * 10 + 6;
                currentDigit++;
              }
            }
            else if((a > 7*42 && a < 8*42 && b > 250 && b < 250 + 42))
            {
              tft.fillRect(7*42+2, 251, 40, 40, TFT_GREEN);
              delay(50);
              tft.fillRect(7*42+2, 251, 40, 40, TFT_BLACK);
              tft.drawString("7", 7*42 + 42/2, 250+42/2);
              if(currentDigit >= 2)
              {
                currentDigit = 2;
              }
              else
              {
                printDigit_in_Stage2_UI(7, currentDigit);
                currentInput = currentInput * 10 + 7;
                currentDigit++;
              }
            }
            else if((a > 8*42 && a < 9*42 && b > 250 && b < 250 + 42))
            {
              tft.fillRect(8*42+2, 251, 40, 40, TFT_GREEN);
              delay(50);
              tft.fillRect(8*42+2, 251, 40, 40, TFT_BLACK);
              tft.drawString("8", 8*42 + 42/2, 250+42/2);
              if(currentDigit >= 2)
              {
                currentDigit = 2;
              }
              else
              {
                printDigit_in_Stage2_UI(8, currentDigit);
                currentInput = currentInput * 10 + 8;
                currentDigit++;
              }
            }
            else if((a > 9*42 && a < 10*42 && b > 250 && b < 250 + 42))
            {
              tft.fillRect(9*42+2, 251, 40, 40, TFT_GREEN);
              delay(50);
              tft.fillRect(9*42+2, 251, 40, 40, TFT_BLACK);
              tft.drawString("9", 9*42 + 42/2, 250+42/2);
              if(currentDigit >= 2)
              {
                currentDigit = 2;
              }
              else
              {
                printDigit_in_Stage2_UI(9, currentDigit);
                currentInput = currentInput * 10 + 9;
                currentDigit++;
              }
            }
            else if((a > 10*42 && a < 480 && b > 250 && b < 250 + 42))
            {
              tft.fillRect(10*42+2, 251, 56, 40, TFT_GREEN);
              delay(50);
              tft.fillRect(10*42+2, 251, 56, 40, TFT_BLACK);
              tft.drawString("Xóa", 10*42 + 60/2, 250+42/2);
              tft.fillRect( 480/2 - 28 + ((currentDigit - 1) * 28), 250 - 41, 28, 39, TFT_BLACK);
              if(currentDigit > 0)
              {
                currentDigit--;
                currentInput = currentInput / 10;
              }
              else
              {
                currentDigit = 0;
              }
            }
            else if((a > 400 && a < 480 && b > 250 - 42 && b < 250))
            {
              
              tft.fillRect(401, 250 - 42 + 1, 78, 40, TFT_GREEN);
              delay(50);
              tft.fillRect(401, 250 - 42 + 1, 78, 40, TFT_BLACK);
              tft.drawString("Nhập", 440, 250-42/2);

              tft.fillRect(0, 250-42, 480, 320 - (320 -(250 - 42)), TFT_BLACK);
              
              tft.setTextColor(TFT_WHITE, TFT_BLACK);
              tft.setTextDatum(MC_DATUM);
              if(gio_flag == 1)
              {
                
                tft.fillRoundRect(131, 111, 48, 48, 12, TFT_BLACK);
                if(currentInput > 23)
                {
                  tft.setTextColor(TFT_RED, TFT_BLACK);
                  tft.drawString("*Thời Gian Không Hợp Lệ*", 480/2, 180);
                  keyboard_Popup_Stage2();
                  break;
                }
                tft.setTextColor(TFT_BLACK, TFT_BLACK);
                tft.drawString("*Thời Gian Không Hợp Lệ*", 480/2, 180);
                tft.setTextColor(TFT_WHITE, TFT_BLACK);
                tft.drawString(String(currentInput), 130 + 25, 110 + 25);
              }
              else if(phut_flag == 1)
              {
                tft.fillRoundRect(251, 111, 48, 48, 12, TFT_BLACK);
                if(currentInput > 59)
                {
                  tft.setTextColor(TFT_RED, TFT_BLACK);
                  tft.drawString("*Thời Gian Không Hợp Lệ*", 480/2, 180);
                  keyboard_Popup_Stage2();
                  break;
                }
                tft.setTextColor(TFT_BLACK, TFT_BLACK);
                tft.drawString("*Thời Gian Không Hợp Lệ*", 480/2, 180);
                tft.setTextColor(TFT_WHITE, TFT_BLACK);
                tft.drawString(String(currentInput), 250 + 25, 110 + 25);
              }
              check_TimeOfDay(currentInput);
              gio_flag = 0;
              phut_flag = 0;
              break;
            }
          }
        }
}
void Stage2_UI()
{
  
  tft.fillScreen(TFT_BLACK);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.setTextDatum(MC_DATUM);
  if(sang_flag == 1)
  {
    
    tft.drawString("Giờ Uống Thuốc Buổi Sáng", 480/2, 80); 
  }
  else if(trua_flag == 1)
  {
    
    tft.drawString("Giờ Uống Thuốc Buổi Trưa", 480/2, 80);
  }
  else if(toi_flag == 1)
  {
    
    tft.drawString("Giờ Uống Thuốc Buổi Tối", 480/2, 80);
  }
  
  tft.drawRoundRect(130, 110, 50, 50, 12, TFT_WHITE);
  tft.drawString("Giờ", 130+50+31, 110+25);
  tft.drawLine(240, 110, 240, 160, TFT_WHITE);
  tft.drawRoundRect(250, 110, 50, 50, 12, TFT_WHITE);
  tft.drawString("Phút", 250 + 50 + 40, 110+25);
  tft.drawRoundRect(100, 220, 280, 50, 12, TFT_WHITE);
  tft.drawString("Không Sử Dụng",240, 220 + 25);
  while(1)
  {
    printTime();
    uint16_t a, b;
    if (tft.getTouch(&a, &b))
    {
      if((a > 130 && a < 130+50 && b > 110 && b < 110 + 50))
      {
        tft.fillRoundRect(131, 111, 48, 48, 12, TFT_GREEN);
        gio_flag = 1;
        gio_done = 1;
        delay(50);
        keyboard_Popup_Stage2();
        
        
      }
      else if((a > 250 && a < 250+50 && b > 110 && b < 110 + 50))
      {
        tft.fillRoundRect(251, 111, 48, 48, 12, TFT_GREEN);
        phut_flag = 1;
        phut_done = 1;
        delay(50);
        keyboard_Popup_Stage2();
        
      }
      else if((a > 100 && a < 100+280 && b > 220 && b < 220+50))
      {
        tft.fillRoundRect(100, 220, 1280, 50, 12, TFT_GREEN);
        delay(50);
        if(sang_flag == 1)
        {
          gio_sang_flag = 1;
          phut_sang_flag = 1;
          noMorning = 1;
        }
        else if(trua_flag == 1)
        {
          gio_trua_flag = 1;
          phut_trua_flag = 1;
          noNoon = 1;
        }
        else if(toi_flag == 1)
        {
          gio_toi_flag = 1;
          phut_toi_flag = 1;
          noNight = 1;
        }
        Stage1_UI();
        break;
      }
    }
    if(gio_done == 1 && phut_done == 1)
    {
      gio_done = 0;
      phut_done = 0;
      tft.setTextColor(TFT_WHITE, TFT_BLACK);
      tft.drawRoundRect(200, 200, 80, 50, 12, TFT_WHITE);
      tft.drawString("Xong", 200 + 40, 200 + 25);
      while(1)
      {
        uint16_t u, v;
        if(tft.getTouch(&u, &v))
        {
          if (u > 200 && u < 200 + 80 && v > 200 && v < 200 + 50)
          {
            tft.fillRoundRect(201, 201, 78, 48, 12, TFT_GREEN);
            delay(50);
            Stage1_UI();
            break;
          }
          
        }
      }
      
      break;
    }
    
  }
  
}
void highlightBox()
{
  if(gio_sang_flag == 1 && phut_sang_flag == 1)
  {
    tft.drawRoundRect(90, 50, 300, 80, 12, TFT_GREEN);
  }
  if(gio_trua_flag == 1 && phut_trua_flag == 1)
  {
    tft.drawRoundRect(90, 140, 300, 80, 12, TFT_GREEN);
  }
  if(gio_toi_flag == 1 && phut_toi_flag == 1)
  {
    tft.drawRoundRect(90, 230, 300, 80, 12, TFT_GREEN);
  }
}
void Stage3_UI()
{
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  Serial.println(count_1);
  Serial.println(count_2);
  Serial.println(count_3);
  Serial.println(drinking_days);

  morningTime = gio_sang*60 + phut_sang;
  noonTime = gio_trua*60 + phut_trua;
  nightTime = gio_toi*60 + phut_toi;
  if(noMorning == 0 && noNoon == 0 && noNight == 0)
  {
    if(morningTime >= noonTime || morningTime >= nightTime || noonTime >= nightTime)
    {
      tft.fillScreen(TFT_BLACK);
      tft.setTextColor(TFT_RED, TFT_BLACK);
      tft.drawString("Thời Gian Nhập Vào Không Hợp Lệ", 240, 100);
      tft.setTextColor(TFT_WHITE, TFT_BLACK);
      tft.drawRoundRect(240 - 60, 250, 120, 50, 12, TFT_WHITE);
      tft.drawString("Làm Lại", 240, 250 + 25);
      while(1)
      {
        uint16_t j, k;
        if(tft.getTouch(&j, &k))
        {
          if(j >= 240-60 && j <= 240+60 && k >= 250 && k <= 250+50)
          {
            ESP.restart();
            break;
          }
        }
      }
    }
  }
  else if(noMorning == 0 && noNoon == 0 && noNoon == 1)
  {
    if(morningTime >= noonTime)
    {
      tft.fillScreen(TFT_BLACK);
      tft.setTextColor(TFT_RED, TFT_BLACK);
      tft.drawString("Thời Gian Nhập Vào Không Hợp Lệ", 240, 100);
      tft.setTextColor(TFT_WHITE, TFT_BLACK);
      tft.drawRoundRect(240 - 60, 250, 120, 50, 12, TFT_WHITE);
      tft.drawString("Làm Lại", 240, 250 + 25);
      while(1)
      {
        uint16_t j, k;
        if(tft.getTouch(&j, &k))
        {
          if(j >= 240-60 && j <= 240+60 && k >= 250 && k <= 250+50)
          {
            ESP.restart();
            break;
          }
        }
      }
    }
  }
  else if(noMorning == 0 && noNoon == 1 && noNoon == 0)
  {
    if(morningTime >= nightTime)
    {
      tft.fillScreen(TFT_BLACK);
      tft.setTextColor(TFT_RED, TFT_BLACK);
      tft.drawString("Thời Gian Nhập Vào Không Hợp Lệ", 240, 100);
      tft.setTextColor(TFT_WHITE, TFT_BLACK);
      tft.drawRoundRect(240 - 60, 250, 120, 50, 12, TFT_WHITE);
      tft.drawString("Làm Lại", 240, 250 + 25);
      while(1)
      {
        uint16_t j, k;
        if(tft.getTouch(&j, &k))
        {
          if(j >= 240-60 && j <= 240+60 && k >= 250 && k <= 250+50)
          {
            ESP.restart();
            break;
          }
        }
      }
    }
  }
  else if(noMorning == 1 && noNoon == 0 && noNoon == 0)
  {
    if(noonTime >= nightTime)
    {
      tft.fillScreen(TFT_BLACK);
      tft.setTextColor(TFT_RED, TFT_BLACK);
      tft.drawString("Thời Gian Nhập Vào Không Hợp Lệ", 240, 100);
      tft.setTextColor(TFT_WHITE, TFT_BLACK);
      tft.drawRoundRect(240 - 60, 250, 120, 50, 12, TFT_WHITE);
      tft.drawString("Làm Lại", 240, 250 + 25);
      while(1)
      {
        uint16_t j, k;
        if(tft.getTouch(&j, &k))
        {
          if(j >= 240-60 && j <= 240+60 && k >= 250 && k <= 250+50)
          {
            ESP.restart();
            break;
          }
        }
      }
    }
  }
  
  if(count_1 >= drinking_days && count_2 >= drinking_days && count_3 >= drinking_days)
  {
    tft.fillScreen(TFT_BLACK);
    tft.drawString("Hoàn Thành Uống Thuốc", 480/2, 50);
    tft.drawRoundRect(5, 120, 225, 70, 12, TFT_WHITE);
    tft.drawRoundRect(240+5, 120, 225, 70, 12, TFT_WHITE);
    tft.drawString("Uống Liều Mới", 5 + 225/2, 120+35);
    tft.drawString("Uống Lại Liều Cũ", 240 + 5 + 225/2, 120+35);
    uint16_t t, y;
    while(1)
    {
      if(tft.getTouch(&t,&y))
      {
        if(t >= 10 && t <= 10+150 && y >= 120 && y <=120+70)
        {
          tft.fillRoundRect(10, 120, 220, 70, 12, TFT_GREEN);
          delay(50);
          ESP.restart();
        }
        else if(t >= 240+10 && t <= 240+10+150 && y >= 120 && y <=120+70)
        {
          tft.fillRoundRect(240+5, 120, 225, 70, 12, TFT_GREEN);
          homing(PUL_1, DIR_1, EndStop_1, &count_1, homing_count_1,homing_flag_1);
          if(homing_flag_1 == 1)
          {
            homing(PUL_2, DIR_2, EndStop_2, &count_2, homing_count_2, homing_count_2);
          }
          if(homing_count_2 == 1)
          {
            homing(PUL_3, DIR_3, EndStop_3, &count_3, homing_count_3, homing_count_3);
          }
          homing_flag_1 = 0;
          homing_flag_2 = 0;
          homing_flag_3 = 0;

          
          Stage3_UI();
        }
      }
    }
    
  }
  
  
  tft.fillScreen(TFT_BLACK);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.setTextDatum(MC_DATUM);
  tft.drawRoundRect(240 - 60, 250, 120, 50, 12, TFT_WHITE);
  tft.drawString("Làm Lại", 240, 250 + 25);
  tft.drawString("Giờ Uống Thuốc Tiếp Theo", 480/2, 80);
  RtcDateTime current = Rtc.GetDateTime();
  int current_Time = current.Hour() * 60 + current.Minute();
  if(noMorning == 0 && noNoon == 0 && noNight == 0)
  {
    if(current_Time >= morningTime && current_Time < noonTime)
    {
      noonFlag = 1;
      tft.drawString(":", 480/2, 134);
      int gioWidth = tft.textWidth(String(gio_trua));
      tft.setCursor(480/2 - 10 - gioWidth, 120);
      tft.print(gio_trua);
      tft.setCursor(480/2 + 10, 120);
      tft.print(phut_trua);
      DS3231AlarmTwo alarm2(
              0,
              gio_trua,
              phut_trua, 
              DS3231AlarmTwoControl_HoursMinutesMatch);
      Rtc.SetAlarmTwo(alarm2);
      Rtc.LatchAlarmsTriggeredFlags();

      attachInterrupt(RtcSquareWavePin, interruptServiceRoutine, FALLING);
    }
    else if(current_Time >= noonTime && current_Time < nightTime)
    {
      nightFlag = 1;
      tft.drawString(":", 480/2, 134);
      int gioWidth = tft.textWidth(String(gio_toi));
      tft.setCursor(480/2 - 10 - gioWidth, 120);
      tft.print(gio_toi);
      tft.setCursor(480/2 + 10, 120);
      tft.print(phut_toi);
      DS3231AlarmTwo alarm2(
              0,
              gio_toi,
              phut_toi, 
              DS3231AlarmTwoControl_HoursMinutesMatch);
      Rtc.SetAlarmTwo(alarm2);
      Rtc.LatchAlarmsTriggeredFlags();

      attachInterrupt(RtcSquareWavePin, interruptServiceRoutine, FALLING);
    }
    else if(current_Time >= nightTime || current_Time < morningTime)
    {
      morningFlag = 1;
      tft.drawString(":", 480/2, 134);
      int gioWidth = tft.textWidth(String(gio_sang));
      tft.setCursor(480/2 - 10 - gioWidth, 120);
      tft.print(gio_sang);
      tft.setCursor(480/2 + 10, 120);
      tft.print(phut_sang);
      DS3231AlarmTwo alarm2(
              0,
              gio_sang,
              phut_sang, 
              DS3231AlarmTwoControl_HoursMinutesMatch);
      Rtc.SetAlarmTwo(alarm2);
      Rtc.LatchAlarmsTriggeredFlags();

      attachInterrupt(RtcSquareWavePin, interruptServiceRoutine, FALLING);
    }
  }
  else
  {
    if(noMorning == 1 && noNoon == 0 && noNight == 0)
    {
      count_1 = drinking_days;
      if(current_Time >= nightTime || current_Time < noonTime )
      {
        noonFlag = 1;
        tft.drawString(":", 480/2, 134);
        int gioWidth = tft.textWidth(String(gio_trua));
        tft.setCursor(480/2 - 10 - gioWidth, 120);
        tft.print(gio_trua);
        tft.setCursor(480/2 + 10, 120);
        tft.print(phut_trua);
        DS3231AlarmTwo alarm2(
                0,
                gio_trua,
                phut_trua, 
                DS3231AlarmTwoControl_HoursMinutesMatch);
        Rtc.SetAlarmTwo(alarm2);
        Rtc.LatchAlarmsTriggeredFlags();

        attachInterrupt(RtcSquareWavePin, interruptServiceRoutine, FALLING);
      }
      else
      {
        nightFlag = 1;
        tft.drawString(":", 480/2, 134);
        int gioWidth = tft.textWidth(String(gio_toi));
        tft.setCursor(480/2 - 10 - gioWidth, 120);
        tft.print(gio_toi);
        tft.setCursor(480/2 + 10, 120);
        tft.print(phut_toi);
        DS3231AlarmTwo alarm2(
                0,
                gio_toi,
                phut_toi, 
                DS3231AlarmTwoControl_HoursMinutesMatch);
        Rtc.SetAlarmTwo(alarm2);
        Rtc.LatchAlarmsTriggeredFlags();

        attachInterrupt(RtcSquareWavePin, interruptServiceRoutine, FALLING);
      }
    }
    else if(noMorning == 0 && noNoon == 1 && noNight == 0)
    {
      count_2 = drinking_days;
      if(current_Time >= nightTime || current_Time < morningTime)
      {
        morningFlag = 1;
        tft.drawString(":", 480/2, 134);
        int gioWidth = tft.textWidth(String(gio_sang));
        tft.setCursor(480/2 - 10 - gioWidth, 120);
        tft.print(gio_sang);
        tft.setCursor(480/2 + 10, 120);
        tft.print(phut_sang);
        DS3231AlarmTwo alarm2(
                0,
                gio_sang,
                phut_sang, 
                DS3231AlarmTwoControl_HoursMinutesMatch);
        Rtc.SetAlarmTwo(alarm2);
        Rtc.LatchAlarmsTriggeredFlags();

        attachInterrupt(RtcSquareWavePin, interruptServiceRoutine, FALLING);
      }
      else
      {
        nightFlag = 1;
        tft.drawString(":", 480/2, 134);
        int gioWidth = tft.textWidth(String(gio_toi));
        tft.setCursor(480/2 - 10 - gioWidth, 120);
        tft.print(gio_toi);
        tft.setCursor(480/2 + 10, 120);
        tft.print(phut_toi);
        DS3231AlarmTwo alarm2(
                0,
                gio_toi,
                phut_toi, 
                DS3231AlarmTwoControl_HoursMinutesMatch);
        Rtc.SetAlarmTwo(alarm2);
        Rtc.LatchAlarmsTriggeredFlags();

        attachInterrupt(RtcSquareWavePin, interruptServiceRoutine, FALLING);
      }
    }
    else if(noMorning == 0 && noNoon == 0 && noNight == 1)
    {
      count_3 = drinking_days;
      if(current_Time >= noonTime || current_Time < morningTime)
      {
        morningFlag = 1;
        tft.drawString(":", 480/2, 134);
        int gioWidth = tft.textWidth(String(gio_sang));
        tft.setCursor(480/2 - 10 - gioWidth, 120);
        tft.print(gio_sang);
        tft.setCursor(480/2 + 10, 120);
        tft.print(phut_sang);
        DS3231AlarmTwo alarm2(
                0,
                gio_sang,
                phut_sang, 
                DS3231AlarmTwoControl_HoursMinutesMatch);
        Rtc.SetAlarmTwo(alarm2);
        Rtc.LatchAlarmsTriggeredFlags();

        attachInterrupt(RtcSquareWavePin, interruptServiceRoutine, FALLING);
      }
      else
      {
        noonFlag = 1;
        tft.drawString(":", 480/2, 134);
        int gioWidth = tft.textWidth(String(gio_trua));
        tft.setCursor(480/2 - 10 - gioWidth, 120);
        tft.print(gio_trua);
        tft.setCursor(480/2 + 10, 120);
        tft.print(phut_trua);
        DS3231AlarmTwo alarm2(
                0,
                gio_trua,
                phut_trua, 
                DS3231AlarmTwoControl_HoursMinutesMatch);
        Rtc.SetAlarmTwo(alarm2);
        Rtc.LatchAlarmsTriggeredFlags();

        attachInterrupt(RtcSquareWavePin, interruptServiceRoutine, FALLING);
      }
    }
    else if(noMorning == 1 && noNoon == 1 && noNight == 0)
    {
      count_1 = drinking_days;
      count_2 = drinking_days;
      nightFlag = 1;
      tft.drawString(":", 480/2, 134);
      int gioWidth = tft.textWidth(String(gio_toi));
      tft.setCursor(480/2 - 10 - gioWidth, 120);
      tft.print(gio_toi);
      tft.setCursor(480/2 + 10, 120);
      tft.print(phut_toi);
      DS3231AlarmTwo alarm2(
              0,
              gio_toi,
              phut_toi, 
              DS3231AlarmTwoControl_HoursMinutesMatch);
      Rtc.SetAlarmTwo(alarm2);
      Rtc.LatchAlarmsTriggeredFlags();

      attachInterrupt(RtcSquareWavePin, interruptServiceRoutine, FALLING);
    }
    else if(noMorning == 1 && noNoon == 0 && noNight == 1)
    {
      count_1 = drinking_days;
      count_3 = drinking_days;
      noonFlag = 1;
      tft.drawString(":", 480/2, 134);
      int gioWidth = tft.textWidth(String(gio_trua));
      tft.setCursor(480/2 - 10 - gioWidth, 120);
      tft.print(gio_trua);
      tft.setCursor(480/2 + 10, 120);
      tft.print(phut_trua);
      DS3231AlarmTwo alarm2(
              0,
              gio_trua,
              phut_trua, 
              DS3231AlarmTwoControl_HoursMinutesMatch);
      Rtc.SetAlarmTwo(alarm2);
      Rtc.LatchAlarmsTriggeredFlags();

      attachInterrupt(RtcSquareWavePin, interruptServiceRoutine, FALLING);
    }
    else if(noMorning == 0 && noNoon == 1 && noNight == 1)
    {
      count_2 = drinking_days;
      count_3 = drinking_days;
      morningFlag = 1;
      tft.drawString(":", 480/2, 134);
      int gioWidth = tft.textWidth(String(gio_sang));
      tft.setCursor(480/2 - 10 - gioWidth, 120);
      tft.print(gio_sang);
      tft.setCursor(480/2 + 10, 120);
      tft.print(phut_sang);
      DS3231AlarmTwo alarm2(
              0,
              gio_sang,
              phut_sang, 
              DS3231AlarmTwoControl_HoursMinutesMatch);
      Rtc.SetAlarmTwo(alarm2);
      Rtc.LatchAlarmsTriggeredFlags();

      attachInterrupt(RtcSquareWavePin, interruptServiceRoutine, FALLING);
    }
  }
  while(1)
  {

    uint16_t j, k;
    if(tft.getTouch(&j, &k))
    {
      if(j >= 240-60 && j <= 240+60 && k >= 250 && k <= 250+50)
      {
        ESP.restart();
        break;
      }
    }
    printTime();
    if(interruptFlag == 1)
    {
      Serial.println("Triggered");
      Serial.print("Count:  ");
      Serial.println(interruptCount);
      interruptFlag = 0;
      if(morningFlag == 1)
      {
        move_one_space(PUL_1, DIR_1, &count_1);
        morningFlag = 0;

      }
      else if(noonFlag == 1)
      {
        move_one_space(PUL_2, DIR_2, &count_2);
        noonFlag = 0;
      }
      else if(nightFlag == 1)
      {
        move_one_space(PUL_3, DIR_3, &count_3);
        nightFlag = 0;
      }
      Rtc.LatchAlarmsTriggeredFlags();
      Stage3_UI();
      
      break;
    }
  }
}

void setup() {
  pinMode(PUL_1, OUTPUT);
  pinMode(DIR_1, OUTPUT);
  pinMode(PUL_2, OUTPUT);
  pinMode(DIR_2, OUTPUT);
  pinMode(PUL_3, OUTPUT);
  pinMode(DIR_3, OUTPUT);
  pinMode(EndStop_1, INPUT_PULLDOWN);
  pinMode(EndStop_2, INPUT_PULLDOWN);
  pinMode(EndStop_3, INPUT_PULLDOWN);
  pinMode(RtcSquareWavePin, INPUT);
  Wire.begin(DAT, CLK);
  Serial.begin(9600);
  tft.init();
  tft.setRotation(1);       // keep what worked for you
  tft.setTouch(calData);   // apply calibration
  if (!SPIFFS.begin(true)) {
  Serial.println("SPIFFS failed!");
  while(1);
  }
  else{
    Serial.println("Success");
  }
  Serial.println(SPIFFS.exists("/NotoSans-Regular28.vlw"));
  tft.loadFont("NotoSans-Regular28");
  Rtc.Begin();
  Rtc.Enable32kHzPin(false);
  Rtc.SetSquareWavePin(DS3231SquareWavePin_ModeAlarmTwo); 
  homing(PUL_1, DIR_1, EndStop_1, &count_1, homing_count_1,homing_flag_1);
  if(homing_flag_1 == 1)
  {
    homing(PUL_2, DIR_2, EndStop_2, &count_2, homing_count_2, homing_count_2);
  }
  if(homing_count_2 == 1)
  {
    homing(PUL_3, DIR_3, EndStop_3, &count_3, homing_count_3, homing_count_3);
  }
  homing_flag_1 = 0;
  homing_flag_2 = 0;
  homing_flag_3 = 0;
  Stage0_UI();
  Stage1_UI();
}

void loop() {
  uint16_t x, y;
  printTime();
  // if(interruptFlag == 1)
  // {
  //   Rtc.LatchAlarmsTriggeredFlags();
  //   interruptFlag = 0;
  //   Serial.println("Minute");
  // }
  if (tft.getTouch(&x, &y)) {
    Serial.printf("Touch: %d %d\n", x, y);

    // Show dot
    tft.fillCircle(x, y, 3, TFT_RED);

    // Check button hit
    if (x > 90 && x < 390 && y > 50 && y < 50 + 80) {
      tft.fillRoundRect(91, 51, 298, 78, 12, TFT_GREEN);
      delay(50);
      tft.fillRoundRect(91, 51, 298, 78, 12, TFT_BLACK);
      tft.setTextColor(TFT_WHITE, TFT_BLACK);
      tft.setCursor((90 + ((300 - 4*12) / 2)), 30 + ((80 - 16) / 2));
      tft.print("Sang");
      sang_flag = 1;
      trua_flag = 0;
      toi_flag = 0;
      Stage2_UI();
      sang_flag = 0;
      highlightBox();
      Serial.print("Gio Sang: ");
      Serial.println(gio_sang);
      Serial.print("Phut Sang: ");
      Serial.println(phut_sang);
      Serial.print("Gio Trua: ");
      Serial.println(gio_trua);
      Serial.print("Phut Trua: ");
      Serial.println(phut_trua);
      Serial.print("Gio Toi: ");
      Serial.println(gio_toi);
      Serial.print("Phut Toi: ");
      Serial.println(phut_toi);
    }
    else if(x > 90 && x < 390 && y > 140 && y < 140 + 80)
    {
      tft.fillRoundRect(91, 141, 298, 78, 12, TFT_GREEN);
      delay(50);
      tft.fillRoundRect(91, 141, 298, 78, 12, TFT_BLACK);
      tft.setTextColor(TFT_WHITE, TFT_BLACK);
      tft.setCursor((90 + ((300 - 4*12) / 2)), 120 + ((80 - 16) / 2));
      tft.print("Trua");
      sang_flag = 0;
      trua_flag = 1;
      toi_flag = 0;
      Stage2_UI();
      trua_flag = 0;
      highlightBox();
      Serial.print("Gio Sang: ");
      Serial.println(gio_sang);
      Serial.print("Phut Sang: ");
      Serial.println(phut_sang);
      Serial.print("Gio Trua: ");
      Serial.println(gio_trua);
      Serial.print("Phut Trua: ");
      Serial.println(phut_trua);
      Serial.print("Gio Toi: ");
      Serial.println(gio_toi);
      Serial.print("Phut Toi: ");
      Serial.println(phut_toi);
    }
    else if(x > 90 && x < 390 && y > 230 && y < 230+80)
    {
      tft.fillRoundRect(91, 231, 298, 78, 12, TFT_GREEN);
      delay(50);
      tft.fillRoundRect(91, 231, 298, 78, 12, TFT_BLACK);
      tft.setTextColor(TFT_WHITE, TFT_BLACK);
      tft.setCursor((90 + ((300 - 3*12) / 2)), 210 + ((80 - 16) / 2));
      tft.print("Toi");
      sang_flag = 0;
      trua_flag = 0;
      toi_flag = 1;
      Stage2_UI();
      highlightBox();
      toi_flag = 0;
      Serial.print("Gio Sang: ");
      Serial.println(gio_sang);
      Serial.print("Phut Sang: ");
      Serial.println(phut_sang);
      Serial.print("Gio Trua: ");
      Serial.println(gio_trua);
      Serial.print("Phut Trua: ");
      Serial.println(phut_trua);
      Serial.print("Gio Toi: ");
      Serial.println(gio_toi);
      Serial.print("Phut Toi: ");
      Serial.println(phut_toi);
    }
  }
  if((gio_sang_flag == 1 && phut_sang_flag == 1) && (gio_trua_flag == 1 && phut_trua_flag == 1) && (gio_toi_flag == 1 && phut_toi_flag == 1))
  {
    gio_sang_flag = 0;
    gio_trua_flag = 0;
    gio_toi_flag = 0;
    phut_sang_flag = 0;
    phut_trua_flag = 0;
    phut_toi_flag = 0;
    Stage3_UI();
  }

} 