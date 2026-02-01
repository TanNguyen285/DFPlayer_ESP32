#define JOY_X 34
#define JOY_Y 35
#define JOY_BTN 15

void initJoystick() {
  pinMode(JOY_BTN, INPUT_PULLUP);  // Nút nhấn joystick
  pinMode(JOY_X, INPUT);
  pinMode(JOY_Y, INPUT);
}

// Hàm đọc vị trí và in ra Serial
void readJoystick() {
  int xValue = analogRead(JOY_X);  // 0 ~ 4095
  int yValue = analogRead(JOY_Y);
  bool isPressed = digitalRead(JOY_BTN) == LOW;

  Serial.print("🎮 Joystick - X: ");
  Serial.print(xValue);
  Serial.print(" | Y: ");
  Serial.print(yValue);
  Serial.print(" | Nhấn: ");
  Serial.println(isPressed ? "CÓ" : "KHÔNG");

  // Tùy chọn hành vi điều khiển dựa trên giá trị
  if (xValue < 1000) {
    Serial.println("⬅️ Trái");
  } else if (xValue > 3000) {
    Serial.println("➡️ Phải");
  }

  if (yValue < 1000) {
    Serial.println("⬆️ Lên");
  } else if (yValue > 3000) {
    Serial.println("⬇️ Xuống");
  }

  if (isPressed) {
    Serial.println("🔘 Nút joystick được nhấn!");
  }

  delay(200);  // Đọc chậm để dễ quan sát
}
