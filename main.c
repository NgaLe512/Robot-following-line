#include "stm32f401xe.h"
#include <stdio.h> // Thư viện để sử dụng hàm sprintf đóng gói chuỗi

//==================================================
// KHAI BÁO BIẾN TOÀN CỤC
//==================================================
uint16_t sensor[8];

uint16_t black_value[8];
uint16_t white_value[8];
uint16_t compare_value[8];

uint8_t digital[8];
uint8_t sensor_mask = 0;

int16_t line_error = 0;
int16_t last_error = 0;
int16_t RememberLine = 0;

uint16_t goal_counter = 0;
uint8_t goal_reached = 0;

int base_speed = 30;

float Kp = 0.07;
float Kd = 0.22;

//==================================================
// DELAY
//==================================================
void delay_ms(uint32_t ms)
{
    for(uint32_t i = 0; i < ms * 4000; i++)
    {
        __NOP();
    }
}

//==================================================
// UART1 CONFIGURATION (NEW)
//==================================================
void UART1_Init(void)
{
    // 1. Bật clock cho GPIOA và bộ USART1
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN;
    RCC->APB2ENR |= RCC_APB2ENR_USART1EN;

    // 2. Cấu hình chân PA9 làm chân TX (Chế độ Alternate Function)
    GPIOA->MODER   &= ~(3 << (9 * 2));
    GPIOA->MODER   |=  (2 << (9 * 2));

    // Chọn AF7 (USART1) cho chân PA9
    GPIOA->AFR[1]  &= ~(0xF << ((9 - 8) * 4));
    GPIOA->AFR[1]  |=  (7 << ((9 - 8) * 4));

    // 3. Cấu hình Tốc độ Baudrate: 115200 (Với PCLK2 mặc định 16MHz)
    // Cấu thức: 16,000,000 / (16 * 115200) = 8.6805
    // Mantissa = 8, Fraction = 0.6805 * 16 = 11 (0x0B)
    USART1->BRR = (8 << 4) | 11;

    // 4. Bật bộ truyền (TE) và kích hoạt bộ điều khiển USART1
    USART1->CR1 |= USART_CR1_TE | USART_CR1_UE;
}

// Hàm gửi 1 ký tự (Byte) qua UART1
void UART1_SendChar(char c)
{
    while (!(USART1->SR & USART_SR_TXE)); // Chờ cho đến khi thanh ghi dữ liệu trống
    USART1->DR = c;
}

// Hàm gửi một chuỗi ký tự qua UART1
void UART1_SendString(const char* str)
{
    while (*str)
    {
        UART1_SendChar(*str++);
    }
}

//==================================================
// PWM MOTOR
//==================================================
void PWM_Motor_Init(void)
{
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN;
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOBEN;

    RCC->APB1ENR |= RCC_APB1ENR_TIM2EN;
    RCC->APB1ENR |= RCC_APB1ENR_TIM3EN;

    // PA0 TIM2_CH1
    GPIOA->MODER &= ~(3 << (0 * 2));
    GPIOA->MODER |=  (2 << (0 * 2));
    GPIOA->AFR[0] &= ~(0xF << (0 * 4));
    GPIOA->AFR[0] |=  (1 << (0 * 4));

    // PA1 TIM2_CH2
    GPIOA->MODER &= ~(3 << (1 * 2));
    GPIOA->MODER |=  (2 << (1 * 2));
    GPIOA->AFR[0] &= ~(0xF << (1 * 4));
    GPIOA->AFR[0] |=  (1 << (1 * 4));

    // PB4 TIM3_CH1
    GPIOB->MODER &= ~(3 << (4 * 2));
    GPIOB->MODER |=  (2 << (4 * 2));
    GPIOB->AFR[0] &= ~(0xF << (4 * 4));
    GPIOB->AFR[0] |=  (2 << (4 * 4));

    // PB5 TIM3_CH2
    GPIOB->MODER &= ~(3 << (5 * 2));
    GPIOB->MODER |=  (2 << (5 * 2));
    GPIOB->AFR[0] &= ~(0xF << (5 * 4));
    GPIOB->AFR[0] |=  (2 << (5 * 4));

    // TIM2
    TIM2->PSC = 16 - 1;
    TIM2->ARR = 1000 - 1;
    TIM2->CCR1 = 0;
    TIM2->CCR2 = 0;

    TIM2->CCMR1 &= ~((7 << 4) | (7 << 12));
    TIM2->CCMR1 |=  (6 << 4);
    TIM2->CCMR1 |=  (6 << 12);

    TIM2->CCMR1 |= TIM_CCMR1_OC1PE;
    TIM2->CCMR1 |= TIM_CCMR1_OC2PE;

    TIM2->CCER |= TIM_CCER_CC1E;
    TIM2->CCER |= TIM_CCER_CC2E;

    TIM2->CR1 |= TIM_CR1_ARPE;
    TIM2->EGR |= TIM_EGR_UG;
    TIM2->CR1 |= TIM_CR1_CEN;

    // TIM3
    TIM3->PSC = 16 - 1;
    TIM3->ARR = 1000 - 1;
    TIM3->CCR1 = 0;
    TIM3->CCR2 = 0;

    TIM3->CCMR1 &= ~((7 << 4) | (7 << 12));
    TIM3->CCMR1 |=  (6 << 4);
    TIM3->CCMR1 |=  (6 << 12);

    TIM3->CCMR1 |= TIM_CCMR1_OC1PE;
    TIM3->CCMR1 |= TIM_CCMR1_OC2PE;

    TIM3->CCER |= TIM_CCER_CC1E;
    TIM3->CCER |= TIM_CCER_CC2E;

    TIM3->CR1 |= TIM_CR1_ARPE;
    TIM3->EGR |= TIM_EGR_UG;
    TIM3->CR1 |= TIM_CR1_CEN;
}

//==================================================
// MOTOR BTS7960
//==================================================
void Motor_Left(int speed)
{
    if(speed > 80) speed = 80;
    if(speed < -80) speed = -80;

    if(speed >= 0)
    {
        TIM2->CCR1 = speed * 10;     // PA0
        TIM2->CCR2 = 0;              // PA1
    }
    else
    {
        TIM2->CCR1 = 0;
        TIM2->CCR2 = (-speed) * 10;
    }
}

void Motor_Right(int speed)
{
    if(speed > 80) speed = 80;
    if(speed < -80) speed = -80;

    if(speed >= 0)
    {
        TIM3->CCR1 = speed * 10;     // PB4
        TIM3->CCR2 = 0;              // PB5
    }
    else
    {
        TIM3->CCR1 = 0;
        TIM3->CCR2 = (-speed) * 10;
    }
}

void Motor_Run(int left, int right)
{
    Motor_Left(left);
    Motor_Right(right);
}

//==================================================
// ADC
//==================================================
void ADC1_Init(void)
{
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN;
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOCEN;

    RCC->APB2ENR |= RCC_APB2ENR_ADC1EN;

    // PC0-PC5 analog
    for(int i = 0; i < 6; i++)
    {
        GPIOC->MODER |= (3 << (i * 2));
    }

    // PA4 PA5 analog
    GPIOA->MODER |= (3 << (4 * 2));
    GPIOA->MODER |= (3 << (5 * 2));

    ADC1->CR2 = 0;
    ADC1->SQR1 = 0;

    ADC1->SMPR1 = 0;
    ADC1->SMPR2 = 0;

    // ADC channels 10-15 nằm ở SMPR1
    for(int ch = 10; ch <= 15; ch++)
    {
        ADC1->SMPR1 |= (7 << ((ch - 10) * 3));
    }

    // ADC channels 4-5 nằm ở SMPR2
    ADC1->SMPR2 |= (7 << (4 * 3));
    ADC1->SMPR2 |= (7 << (5 * 3));

    ADC1->CR2 |= ADC_CR2_ADON;

    delay_ms(10);
}

uint16_t ADC_Read(uint8_t channel)
{
    ADC1->SQR3 = channel;

    ADC1->CR2 |= ADC_CR2_SWSTART;

    while(!(ADC1->SR & ADC_SR_EOC));

    return ADC1->DR;
}

//==================================================
// SENSOR
//==================================================
void Read_All_Sensor(void)
{
    sensor[0] = ADC_Read(10);   // PC0
    sensor[1] = ADC_Read(11);   // PC1
    sensor[2] = ADC_Read(12);   // PC2
    sensor[3] = ADC_Read(13);   // PC3
    sensor[4] = ADC_Read(14);   // PC4
    sensor[5] = ADC_Read(15);   // PC5
    sensor[6] = ADC_Read(4);    // PA4
    sensor[7] = ADC_Read(5);    // PA5
}

void Convert_To_Digital(void)
{
    sensor_mask = 0;

    for(int i = 0; i < 8; i++)
    {
        sensor_mask <<= 1;

        if(sensor[i] < compare_value[i])
        {
            digital[i] = 1;
            sensor_mask |= 1;
        }
        else
        {
            digital[i] = 0;
        }
    }
}

//==================================================
// PID CALCULATE
//==================================================
int16_t Calculate_Line_Error(void)
{
    int32_t avg = 0;
    int32_t sum = 0;

    int weight[8] =
    {
        -3500, -2500, -1500, -500,
          500,  1500,  2500,  3500
    };

    for(int i = 0; i < 8; i++)
    {
        int value;

        if(sensor[i] < compare_value[i])
        {
            value = compare_value[i] - sensor[i];
        }
        else
        {
            value = 0;
        }

        avg += (int32_t)value * weight[i];
        sum += value;
    }

    if(sum == 0)
    {
        if(RememberLine > 0) return 3500;
        if(RememberLine < 0) return -3500;
        return last_error;
    }

    return avg / sum;
}

//==================================================
// LINE FOLLOW MAIN LOGIC
//==================================================
void Line_Follow(void)
{
    Convert_To_Digital();

    // =========================
    // DETECT GOAL
    // =========================
    if(sensor_mask == 0xFF)   // 8 sensor đều thấy line
    {
    	goal_counter++;

        // khoảng 300ms
        if(goal_counter > 18)   // 150 * 2ms ≈ 300ms
        {
        	goal_reached = 1;
            Motor_Run(0, 0);
            return;
        }
    }
    else
   {
    	goal_counter = 0;
   }

        if(goal_reached)
        {
            Motor_Run(0, 0);
            return;
        }

    if(sensor_mask & 0x01)
    {
        RememberLine = 1;
    }
    else if(sensor_mask & 0x80)
    {
        RememberLine = -1;
    }

    line_error = Calculate_Line_Error();
    if(line_error > -120 && line_error < 120)
    {
        line_error = 0;
    }

    int16_t P = line_error;
    int16_t D = line_error - last_error;

    int16_t turn = (Kp * P) + (Kd * D);

    last_error = line_error;

    int left_speed  = base_speed + turn;
    int right_speed = base_speed - turn;

    if(sensor_mask == 0x00)
    {
        if(RememberLine > 0)
        {
            Motor_Run(80, -40);
        }
        else if(RememberLine < 0)
        {
            Motor_Run(-40, 80);
        }
        else
        {
            Motor_Run(0, 0);
        }
    }
    else
    {
        Motor_Run(left_speed, right_speed);
    }
}

//==================================================
// MAIN APPLICATION
//==================================================
int main(void)
{
    // Khởi tạo các ngoại vi
    ADC1_Init();
    PWM_Motor_Init();
    UART1_Init(); // Kích hoạt bộ truyền UART1 không dây sang ESP8266

    // KHỞI TẠO MẢNG CALIB BAN ĐẦU
    for(int i = 0; i < 8; i++)
    {
        black_value[i] = 4095;
        white_value[i] = 0;
    }

    // TỰ ĐỘNG CALIB TRONG KHỎANG 5 GIÂY
    // Quét cảm biến liên tục để lưu giá trị Min/Max (Đen/Trắng)
    for(int t = 0; t < 70; t++) // 500 * 10ms = 5000ms (5 giây)
    {
        Read_All_Sensor();

        for(int i = 0; i < 8; i++)
        {
            if(sensor[i] < black_value[i])
            {
                black_value[i] = sensor[i];
            }

            if(sensor[i] > white_value[i])
            {
                white_value[i] = sensor[i];
            }
        }

        delay_ms(10);
    }

    // Tính toán giá trị trung vị để phân biệt vạch
    for(int i = 0; i < 8; i++)
    {
        compare_value[i] = (black_value[i] + white_value[i]) / 2;
    }

    delay_ms(1000);

    // Các biến phục vụ việc gửi dữ liệu định kỳ
    char tx_buffer[128];
    uint32_t log_counter = 0;

    while(1)
    {
        Read_All_Sensor(); // Đọc dữ liệu từ thanh cảm biến
        Line_Follow();     // Tính toán PID điều khiển bánh xe chạy xe

        // Điều tiết tần suất gửi dữ liệu lên PuTTY (Mỗi vòng loop chạy hết 2ms)
        // Cứ sau 100 vòng loop (~200ms), đóng gói dữ liệu và gửi 1 lần qua UART1
        log_counter++;
        if(log_counter >= 100)
        {
            log_counter = 0;

            // Định dạng chuỗi xuất ra PuTTY trực quan
            sprintf(tx_buffer, "ADC: [%4d %4d %4d %4d %4d %4d %4d %4d] | Error: %d\r\n",
                    sensor[0], sensor[1], sensor[2], sensor[3],
                    sensor[4], sensor[5], sensor[6], sensor[7], line_error);

            // Gửi chuỗi vừa đóng gói sang ESP8266 để phát Wi-Fi
            UART1_SendString(tx_buffer);
        }

        delay_ms(2); // Chu kỳ lấy mẫu thuật toán dò line là 2ms
    }
}
