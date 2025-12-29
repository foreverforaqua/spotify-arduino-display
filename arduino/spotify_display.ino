#include <LiquidCrystal.h>
#include <IRremote.h>

LiquidCrystal lcd(12,11,2,3,4,5);  // RS,E,D4,D5,D6,D7
const int IR_PIN = 8;

#define IR_NEXT    0x43
#define IR_PREV    0x44
#define IR_TOGGLE  0x40
#define IR_VOLUP   0x46
#define IR_VOLDOWN 0x15

String title="-", artist="-", lastTop="", lastBot="";

const unsigned long STEP_MS = 450, PAUSE_MS = 600;
const int PAD_AFTER = 3;

struct LineState {
  int idx = 0, steps = 0;
  unsigned long nextMs = 0;
  bool active = false;
} tState, aState;

static String fit16(const String& s){
  if ((int)s.length() >= 16) return s.substring(0,16);
  String o = s;
  while ((int)o.length() < 16) o += ' ';
  return o;
}

static String window16(const String& s, int idx){
  String o; o.reserve(16);
  for (int i=0; i<16; i++){
    int j = idx + i;
    o += (j < (int)s.length()) ? s[j] : ' ';
  }
  return o;
}

static void startScroll(const String& s, LineState& st){
  if ((int)s.length() <= 16){
    st.active = false; st.idx = 0;
    return;
  }
  st.idx = 0;
  st.steps = max(0, (int)s.length() + PAD_AFTER - 16);
  st.nextMs = millis() + PAUSE_MS;
  st.active = true;
}

static void tickLine(LineState& st){
  if (!st.active) return;
  unsigned long now = millis();
  if (now < st.nextMs) return;

  st.idx++;
  st.nextMs = now + STEP_MS;

  if (st.idx >= st.steps){
    st.active = false;
    st.idx = 0;
  }
}

static void draw(){
  String top = (tState.active && (int)title.length() > 16) ? window16(title, tState.idx) : fit16(title);
  String bot = (aState.active && (int)artist.length() > 16) ? window16(artist, aState.idx) : fit16(artist);

  if (top != lastTop){
    lcd.setCursor(0,0);
    lcd.print(top);
    lastTop = top;
  }
  if (bot != lastBot){
    lcd.setCursor(0,1);
    lcd.print(bot);
    lastBot = bot;
  }
}

static void parseNP(char* line){
  if (strncmp(line, "NP|", 3) != 0) return;

  char* p = line + 3;
  char* t = strtok(p, "|");
  char* a = strtok(NULL, "|");
  if (!t || !a) return;

  String T = t, A = a;
  bool changed = false;

  if (T != title){ title = T; startScroll(title, tState); changed = true; }
  if (A != artist){ artist = A; startScroll(artist, aState); changed = true; }

  if (changed) draw();
}

static void sendCmd(const char* s){ Serial.println(s); }

static void handleIR(){
  if (!IrReceiver.decode()) return;

  uint8_t cmd = IrReceiver.decodedIRData.command;
  bool rep = IrReceiver.decodedIRData.flags & IRDATA_FLAGS_IS_REPEAT;

  if (cmd == IR_NEXT && !rep)        sendCmd("CMD:NEXT");
  else if (cmd == IR_PREV && !rep)   sendCmd("CMD:PREV");
  else if (cmd == IR_TOGGLE && !rep) sendCmd("CMD:TOGGLE");
  else if (cmd == IR_VOLUP)          sendCmd("CMD:VOLUP");
  else if (cmd == IR_VOLDOWN)        sendCmd("CMD:VOLDOWN");

  IrReceiver.resume();
}

void setup(){
  lcd.begin(16,2);
  lcd.print("Spotify Ready");
  lcd.setCursor(0,1);
  lcd.print("Waiting...");

  Serial.begin(115200);
  delay(200);                 // safer than while(!Serial) for Uno/Nano

  IrReceiver.begin(IR_PIN, ENABLE_LED_FEEDBACK);

  startScroll(title, tState);
  startScroll(artist, aState);
  draw();
}

void loop(){
  handleIR();

  tickLine(tState);
  tickLine(aState);
  draw();

  static char buf[220];
  static size_t idx = 0;

  while (Serial.available()){
    char c = (char)Serial.read();
    if (c == '\r') continue;

    if (c == '\n' || idx >= sizeof(buf) - 1){
      buf[idx] = '\0';
      if (idx > 0) parseNP(buf);
      idx = 0;
    } else {
      buf[idx++] = c;
    }
  }

  delay(10);
}