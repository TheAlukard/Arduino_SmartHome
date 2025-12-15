#include <Adafruit_Sensor.h>
#include <DHT.h>
#include <DHT_U.h>
#include <Servo.h>
#include <LiquidCrystal_I2C.h>
#include <string.h>
#include <stdlib.h>

#define lcdSDA     A4
#define lcdSCL     A5
#define buzzerPin  12
#define buzzer2Pin  9
#define servoPin    3
#define buttonPin  13
#define ledPin     11
#define rainPin    A0
#define flamePin    4
#define irPin       8
#define dhtPin      7
#define trigPin     5  
#define echoPin     6
#define smokePin   A1
 
#define DHTTYPE DHT11

LiquidCrystal_I2C lcd(0x27,20,4);
DHT_Unified dht(dhtPin, DHTTYPE);

Servo servo;
sensor_t sensor;
uint32_t dht_delay;

void setup()
{
  pinMode(buzzerPin, OUTPUT);
  pinMode(buzzer2Pin, OUTPUT);
  pinMode(servoPin, OUTPUT);
  pinMode(buttonPin, INPUT);
  pinMode(rainPin, INPUT);
  pinMode(ledPin, OUTPUT);
  pinMode(irPin, INPUT);
  pinMode(trigPin, OUTPUT);  
	pinMode(echoPin, INPUT);
  pinMode(smokePin, INPUT);
  pinMode(flamePin, INPUT);


  lcd.init();
  lcd.backlight();
  servo.attach(servoPin);
  servo.write(-servo.read());
  Serial.begin(9600);

  dht.begin();
  dht.temperature().getSensor(&sensor);
  Serial.println(F("------------------------------------"));
  Serial.println(F("Temperature Sensor"));
  Serial.print  (F("Sensor Type: ")); Serial.println(sensor.name);
  Serial.print  (F("Driver Ver:  ")); Serial.println(sensor.version);
  Serial.print  (F("Unique ID:   ")); Serial.println(sensor.sensor_id);
  Serial.print  (F("Max Value:   ")); Serial.print(sensor.max_value); Serial.println(F("°C"));
  Serial.print  (F("Min Value:   ")); Serial.print(sensor.min_value); Serial.println(F("°C"));
  Serial.print  (F("Resolution:  ")); Serial.print(sensor.resolution); Serial.println(F("°C"));
  Serial.println(F("------------------------------------"));

  dht.humidity().getSensor(&sensor);
  Serial.println(F("Humidity Sensor"));
  Serial.print  (F("Sensor Type: ")); Serial.println(sensor.name);
  Serial.print  (F("Driver Ver:  ")); Serial.println(sensor.version);
  Serial.print  (F("Unique ID:   ")); Serial.println(sensor.sensor_id);
  Serial.print  (F("Max Value:   ")); Serial.print(sensor.max_value); Serial.println(F("%"));
  Serial.print  (F("Min Value:   ")); Serial.print(sensor.min_value); Serial.println(F("%"));
  Serial.print  (F("Resolution:  ")); Serial.print(sensor.resolution); Serial.println(F("%"));
  Serial.println(F("------------------------------------"));
  dht_delay = sensor.min_delay / 1000;
}

bool button_high = false;
bool button_pressed = false;
bool flame_on = false;
bool intimate = false;
bool snoop_dog = false;
bool buzzer1 = false;
bool buzzer2 = false;
double distance = 0.f;
unsigned long oldTime = millis();
float temperature, humidity;
int servo_err_margin = 5;
char* rain_animation[] = {
  " |",
  "||",
  "| ",
  "  ",
};
const int rain_animation_count = sizeof(rain_animation) / sizeof(rain_animation[0]);
int rain_animation_i = 0;
int rain_animation_j = 0;

void open_servo()
{
  int angle = servo.read();
  if (angle <= servo_err_margin) 
    servo.write(90 - angle);
}

double ultrasonic_update()
{
  digitalWrite(trigPin, LOW);  
	delayMicroseconds(2);  
	digitalWrite(trigPin, HIGH);  
	delayMicroseconds(10);  
	digitalWrite(trigPin, LOW);  
  unsigned long duration = pulseIn(echoPin, HIGH); 
  distance = (duration*.0343)/2;
}

void close_servo()
{
  int angle = servo.read();
  if (angle >= 90 - servo_err_margin)
    servo.write(-angle);
}

void dht_update()
{
  if (millis() - oldTime <= dht_delay) return;

  sensors_event_t event;
  dht.temperature().getEvent(&event);

  if (isnan(event.temperature)) {
    Serial.println(F("Error reading temperature!"));
  }
  else {
    Serial.print(F("Temperature: "));
    temperature = event.temperature;
    Serial.print(temperature);
    Serial.println(F("°C"));
  }
  // Get humidity event and print its value.
  dht.humidity().getEvent(&event);
  if (isnan(event.relative_humidity)) {
    Serial.println(F("Error reading humidity!"));
  }
  else {
    Serial.print(F("Humidity: "));
    humidity = event.relative_humidity;
    Serial.print(humidity);
    Serial.println(F("%"));
  }

  oldTime = millis();
}

void rain_check ()
{
  if (analogRead(rainPin) >= 450) return;

  lcd.setCursor(14, 0);
  lcd.print(rain_animation[rain_animation_i]);
  if (rain_animation_i > 0) {
    lcd.setCursor(14, 1);
    lcd.print(rain_animation[rain_animation_j]);
    rain_animation_j++;
  }

  rain_animation_i++;

  if (rain_animation_i >= rain_animation_count) rain_animation_i = 0;
  if (rain_animation_j >= rain_animation_count) rain_animation_j = 0;
}

void button_update()
{
  button_pressed = false;
  if (digitalRead(buttonPin) == HIGH) {
    if (!button_high) button_high = true;
  }
  else if (button_high) {
    button_high = false;
    button_pressed = true;
  }
}

void smoke_update()
{
  int smoke = analogRead(smokePin);
  if (smoke > 60) snoop_dog = true;
  else snoop_dog = false;
}

void flame_update()
{
  int flame = digitalRead(flamePin);
  if (flame == LOW) flame_on = true;
  else flame_on = false;
}

void welcome()
{
  lcd.clear();
  lcd.setCursor(0, 0);
  const char *word = "     WELCOME";
  char *ptr = word;
  for (;*ptr != '\0'; ptr++) {
    lcd.print(*ptr);
    delay(150);
  }
  lcd.setCursor(0, 0);
  ptr = word;
  for (;*ptr != '\0'; ptr++) {
    lcd.print(" ");
    delay(150);
  }
}

void display_temps()
{
  lcd.setCursor(0, 0);
  lcd.print("T: ");
  lcd.print(temperature, 1);
  lcd.print("C");

  lcd.setCursor(0, 1);
  lcd.print("H: ");
  lcd.print(humidity, 1);
  lcd.print("%");
}

void servo_update()
{
  if (!button_pressed) return;
  open_servo();
  welcome();
  close_servo();
}

void buzzers_update()
{
  if (buzzer1) digitalWrite(buzzerPin, HIGH);
  else if (digitalRead(buzzer1) == HIGH) digitalWrite(buzzerPin, LOW);
  if (buzzer2) digitalWrite(buzzer2Pin, HIGH);
  else if (digitalRead(buzzer2) == HIGH) digitalWrite(buzzer2Pin, LOW);
}

void loop() 
{
  lcd.clear();
  digitalWrite(ledPin, LOW);
  button_update();
  servo_update();
  ultrasonic_update();

  rain_check();
  dht_update();
  flame_update();
  smoke_update();
  display_temps();

 if (flame_on) {
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("FIRE DETECTED!!");
    digitalWrite(ledPin, HIGH);
    buzzer1 = true;
  }
  else if (snoop_dog) {
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("SMOKE DETECTED!!!");
    buzzer1 = true;
  }
  else {
    buzzer1 = false;
  }

  if (distance < 20.f) {
    buzzer2 = true;
  }
  else {
    buzzer2 = false;
  }

  buzzers_update();
  
  delay(250);
}
