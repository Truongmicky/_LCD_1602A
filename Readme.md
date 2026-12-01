# Dự án: Giao tiếp LCD1602A (Chế độ 8-bit) với STM32F103C8T6

Tài liệu này mô tả chi tiết cách mô hình hóa phần cứng, cấu hình STM32CubeMX, thông số Datasheet của **LCD1602A (IC điều khiển HD44780)** và mã nguồn điều khiển bằng thư viện **STM32 HAL** trên trình biên dịch **Keil C (MDK-ARM V5)**.

## 1. Tổng quan cấu hình hệ thống (Từ file `Bai2_LCD.ioc`)

* **Vi điều khiển:** `STM32F103C8T6` (ARM Cortex-M3, LQFP48).

* **Xung nhịp hệ thống (SYSCLK):** `72 MHz` (Sử dụng thạch anh ngoài HSE `8 MHz` qua bộ nhân PLL $\times 9$).

* **Giao tiếp nạp & Debug:** `Serial Wire (SWD)` qua chân `PA13` (SWDIO) và `PA14` (SWCLK).

* **IDE / Toolchain:** STM32CubeMX v6.18.1 + Keil MDK-ARM V5.32.

### Bảng phân chân (Pinout Mapping)

Dựa trên cấu hình GPIO Output trong dự án, các chân kết nối giữa STM32 và LCD1602A được quy hoạch như sau:

| Chân STM32 | Chế độ | Chân LCD1602A | Chức năng | 
| ----- | ----- | ----- | ----- | 
| **PB0** | `GPIO_Output` | **RS** (Pin 4) | Chọn thanh ghi (`0`: Lệnh, `1`: Dữ liệu) | 
| **PB1** | `GPIO_Output` | **RW** (Pin 5) | Đọc/Ghi (`0`: Ghi vào LCD, `1`: Đọc từ LCD) | 
| **PB10** | `GPIO_Output` | **E** (Pin 6) | Xung cho phép (Enable - kích cạnh xuống) | 
| **PA0** | `GPIO_Output` | **D0** (Pin 7) | Bit dữ liệu 0 (LSB) | 
| **PA1** | `GPIO_Output` | **D1** (Pin 8) | Bit dữ liệu 1 | 
| **PA2** | `GPIO_Output` | **D2** (Pin 9) | Bit dữ liệu 2 | 
| **PA3** | `GPIO_Output` | **D3** (Pin 10) | Bit dữ liệu 3 | 
| **PA4** | `GPIO_Output` | **D4** (Pin 11) | Bit dữ liệu 4 | 
| **PA5** | `GPIO_Output` | **D5** (Pin 12) | Bit dữ liệu 5 | 
| **PA6** | `GPIO_Output` | **D6** (Pin 13) | Bit dữ liệu 6 | 
| **PA7** | `GPIO_Output` | **D7** (Pin 14) | Bit dữ liệu 7 (MSB) | 

## 2. Sơ đồ khối & Mô hình hóa (Block Diagram)

Mô hình hóa luồng điều khiển từ nhân ARM Cortex-M3 ra màn hình LCD1602A thông qua 2 nhóm đường truyền: **Control Bus** (Điều khiển) và **Data Bus** (Dữ liệu 8-bit).

```
flowchart LR
    subgraph STM32F103C8T6
        CPU[ARM Cortex-M3\n72 MHz]
        GPIOB[Port B\nPB0, PB1, PB10]
        GPIOA[Port A\nPA0 - PA7]
        CPU --> GPIOB
        CPU --> GPIOA
    end

    subgraph LCD1602A [Module LCD1602A - HD44780]
        CTRL[Control Logic\nRS, RW, E]
        DATA[8-bit Data Register\nD0 - D7]
        DDRAM[DDRAM / CGROM]
        DISPLAY[Màn hình 16x2]
        
        CTRL --> DDRAM
        DATA --> DDRAM
        DDRAM --> DISPLAY
    end

    GPIOB -- "Control Bus (RS, RW, E)" --> CTRL
    GPIOA -- "Data Bus (8-bit D0..D7)" --> DATA

```

*(Ghi chú: Bạn có thể chèn ảnh chụp mạch thực tế hoặc sơ đồ nguyên lý Proteus vào đây bằng cú pháp `![Sơ đồ mạch](link_anh.png)`)*

## 3. Thông số Datasheet LCD1602A (Chuẩn HD44780)

### 3.1. Giản đồ thời gian ghi dữ liệu (Write Timing Diagram)

Để LCD1602A nhận được lệnh hoặc ký tự, vi điều khiển phải tuân thủ trình tự tạo xung tại chân **E (Enable)**:

1. Thiết lập chân **RS** (`0` cho lệnh, `1` cho dữ liệu) và **RW** (`0` để ghi).

2. Đưa 8 bit dữ liệu lên các chân **D0 - D7** (`PA0 - PA7`).

3. Kéo chân **E** lên mức cao (`1`) trong khoảng thời gian tối thiểu $t_{PW} \ge 450\text{ ns}$.

4. Kéo chân **E** xuống mức thấp (`0`) để LCD chốt dữ liệu tại cạnh xuống.

5. Chờ thời gian thực thi lệnh (thường khoảng $37\ \mu\text{s}$ đến $1.52\text{ ms}$ tùy lệnh).

### 3.2. Bảng tập lệnh cơ bản (Instruction Set)

| Lệnh | RS | RW | D7..D0 (Hex) | Mô tả chức năng | Thời gian thực thi | 
| ----- | ----- | ----- | ----- | ----- | ----- | 
| **Clear Display** | 0 | 0 | `0x01` | Xóa toàn bộ màn hình, đưa con trỏ về (0,0) | $1.52\text{ ms}$ | 
| **Return Home** | 0 | 0 | `0x02` | Đưa con trỏ về vị trí đầu (0,0) | $1.52\text{ ms}$ | 
| **Entry Mode Set** | 0 | 0 | `0x06` | Tự động tăng địa chỉ con trỏ sang phải | $37\ \mu\text{s}$ | 
| **Display ON/OFF** | 0 | 0 | `0x0C` | Bật màn hình, tắt con trỏ | $37\ \mu\text{s}$ | 
| **Function Set** | 0 | 0 | `0x38` | Chế độ **8-bit**, 2 dòng, font 5x8 | $37\ \mu\text{s}$ | 
| **Set DDRAM Dòng 1** | 0 | 0 | `0x80 + col` | Di chuyển con trỏ đến dòng 1, cột `col` (0-15) | $37\ \mu\text{s}$ | 
| **Set DDRAM Dòng 2** | 0 | 0 | `0xC0 + col` | Di chuyển con trỏ đến dòng 2, cột `col` (0-15) | $37\ \mu\text{s}$ | 

## 4. Mã nguồn triển khai (STM32 HAL Driver)

Dưới đây là các hàm chuẩn hóa để điều khiển LCD1602A chế độ 8-bit tương ứng với cấu hình chân trong `Bai2_LCD.ioc`. Bạn có thể đặt đoạn code này vào `main.c` (trong vùng `/* USER CODE BEGIN 0 */`).

```
#include "main.h"

// Định nghĩa chân điều khiển theo cấu hình .ioc
#define LCD_RS_PIN   GPIO_PIN_0
#define LCD_RW_PIN   GPIO_PIN_1
#define LCD_E_PIN    GPIO_PIN_10
#define LCD_CTRL_PORT GPIOB

// Hàm đẩy 8-bit dữ liệu ra PA0 - PA7
void LCD_Send8Bit(uint8_t data) {
    // Ghi trực tiếp vào thanh ghi ODR của Port A (chỉ cập nhật 8 bit thấp PA0..PA7)
    GPIOA->ODR = (GPIOA->ODR & 0xFF00) | data;
    
    // Tạo xung Enable (E: High -> Low)
    HAL_GPIO_WritePin(LCD_CTRL_PORT, LCD_E_PIN, GPIO_PIN_SET);
    HAL_Delay(1); // Đảm bảo độ rộng xung > 450ns
    HAL_GPIO_WritePin(LCD_CTRL_PORT, LCD_E_PIN, GPIO_PIN_RESET);
    HAL_Delay(1);
}

// Hàm gửi lệnh (RS = 0, RW = 0)
void LCD_WriteCmd(uint8_t cmd) {
    HAL_GPIO_WritePin(LCD_CTRL_PORT, LCD_RS_PIN, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(LCD_CTRL_PORT, LCD_RW_PIN, GPIO_PIN_RESET);
    LCD_Send8Bit(cmd);
}

// Hàm gửi dữ liệu ký tự (RS = 1, RW = 0)
void LCD_WriteData(uint8_t data) {
    HAL_GPIO_WritePin(LCD_CTRL_PORT, LCD_RS_PIN, GPIO_PIN_SET);
    HAL_GPIO_WritePin(LCD_CTRL_PORT, LCD_RW_PIN, GPIO_PIN_RESET);
    LCD_Send8Bit(data);
}

// Hàm khởi tạo LCD1602A theo chuẩn Datasheet
void LCD_Init(void) {
    HAL_Delay(50);       // Chờ LCD ổn định nguồn (> 40ms)
    LCD_WriteCmd(0x38);  // Giao tiếp 8-bit, 2 dòng, font 5x8
    LCD_WriteCmd(0x0C);  // Bật hiển thị, tắt con trỏ
    LCD_WriteCmd(0x06);  // Tự động dịch con trỏ sang phải
    LCD_WriteCmd(0x01);  // Xóa màn hình
    HAL_Delay(2);        // Lệnh 0x01 cần > 1.52ms
}

// Hàm in chuỗi ký tự
void LCD_Print(char *str) {
    while (*str) {
        LCD_WriteData(*str++);
    }
}

// Hàm đặt vị trí con trỏ (row: 0 hoặc 1, col: 0..15)
void LCD_SetCursor(uint8_t row, uint8_t col) {
    uint8_t addr = (row == 0) ? (0x80 + col) : (0xC0 + col);
    LCD_WriteCmd(addr);
}

```

### Sử dụng trong hàm `main()`

```
int main(void) {
    HAL_Init();
    SystemClock_Config();
    MX_GPIO_Init();

    LCD_Init();
    LCD_SetCursor(0, 0);
    LCD_Print("STM32F103C8T6");
    LCD_SetCursor(1, 0);
    LCD_Print("LCD1602A 8-Bit!");

    while (1) {
        // Vòng lặp chính
    }
}

```

## 5. Hướng dẫn Build & Nạp chương trình

1. Mở file `Bai2_LCD.ioc` bằng **STM32CubeMX** nếu muốn chỉnh sửa chân, sau đó nhấn **GENERATE CODE**.

2. Mở project trong thư mục `MDK-ARM/` bằng **Keil uVision 5**.

3. Nhấn **F7** (Build) để biên dịch mã nguồn.
4. <img width="758" height="404" alt="image" src="https://github.com/user-attachments/assets/1181b509-2fe1-4a3f-b391-4c64b734da21" />


5. Kết nối mạch nạp **ST-Link V2** vào chân `PA13 (SWDIO)` và `PA14 (SWCLK)` trên STM32F103C8T6.

6. Nhấn **F8** (Download) để nạp code xuống vi điều khiển và nhấn nút Reset trên board.
