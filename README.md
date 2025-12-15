# Лабораторна робота (Варіант 6) — STM32 + MPU6500 (I2C) | Інклінометр на акселерометрі

Цей проєкт реалізує зчитування даних **акселерометра MPU6500** по **I2C** на платі **STM32** (CubeIDE/HAL) та обчислення кутів **крену (Roll)** і **тангажу (Pitch)**.  
Значення змінних доступні для перегляду в **Live Expressions** під час Debug.

---

## 1) Обладнання
- Плата: STM32 (CubeIDE)
- Датчик: MPU6500 (I2C режим)
- Дроти + (за потреби) pull-up резистори на SDA/SCL

---

## 2) Підключення MPU6500 (I2C)
MPU6500 → STM32:
- **VCC** → 3.3V  
- **GND** → GND  
- **SCL** → I2C1_SCL  
- **SDA** → I2C1_SDA  
- **AD0** → GND (адреса 0x68) або 3.3V (адреса 0x69)  
- **CS** → 3.3V (для I2C режиму, якщо модуль має CS)

> Якщо AD0 = 1, у коді потрібно змінити адресу на `(0x69<<1)`.

---

## 3) Налаштування в STM32CubeIDE / CubeMX
У файлі `.ioc`:
- **SYS → Debug: Serial Wire (SWD)** (для Debug та Live Expressions)
- **I2C1 Enabled**
  - Частота: `100 kHz` (можна 400 kHz, якщо шина стабільна)
  - Піни: залежить від плати (PB6/PB7 або PB8/PB9 тощо)

---

## 4) Основні моменти коду (що зроблено)
### 4.1. I2C обмін із MPU6500
- Запис у регістри через `HAL_I2C_Mem_Write()`
- Читання регістрів через `HAL_I2C_Mem_Read()`

Основні регістри:
- `WHO_AM_I (0x75)` — перевірка ідентифікатора датчика  
- `PWR_MGMT_1 (0x6B)` — вихід зі sleep  
- `ACCEL_CONFIG (0x1C)` — діапазон акселерометра (**±2g**)  
- `SMPLRT_DIV (0x19)` — частота виходу (приблизно ~75 Гц)  
- `ACCEL_XOUT_H (0x3B)` — читання AX, AY, AZ

### 4.2. Перерахунок у фізичні одиниці
Сирі значення `ax_raw, ay_raw, az_raw` перетворюються в **g**:
- `ax_g = ax_raw / 16384.0`
- `ay_g = ay_raw / 16384.0`
- `az_g = az_raw / 16384.0`

(16384 LSB/g відповідає діапазону ±2g)

### 4.3. Обчислення кутів інклінометра
Кути (в градусах) рахуються з акселерометра:
- **Roll** (крен): `atan2(ay, az)`
- **Pitch** (тангаж): `atan2(-ax, sqrt(ay^2 + az^2))`

Результат:
- `roll_deg`
- `pitch_deg`

### 4.4. Частота оновлення
У циклі `while(1)` дані зчитуються та обчислюються приблизно з періодом ~13 мс (≈75 Гц).

---

## 5) Live Expressions (що дивитися в Debug)
Додай у **Expressions / Live Expressions** такі змінні:

**Статус/перевірка:**
- `mpu_ok` (1 — ініціалізація успішна, 0 — проблема)
- `mpu_whoami` (очікувано 0x70 або 0x68)
- `loop_cnt` (лічильник циклів, має зростати)

**Сирі дані:**
- `ax_raw`
- `ay_raw`
- `az_raw`

**Дані в g:**
- `ax_g`
- `ay_g`
- `az_g`

**Кути:**
- `roll_deg`
- `pitch_deg`



---

## 7) Фото/скріншоти 
### 7.1 Фото збірки “вживу”
> <img width="785" height="1280" alt="image" src="https://github.com/user-attachments/assets/c104e6e7-4970-4dce-93e5-1dc4785d60be" />

![Фото збірки вживу](images/build_real.jpg)

### 7.2 Розпіновка в IDE 
> *<img width="1920" height="1028" alt="Снимок экрана (983)" src="https://github.com/user-attachments/assets/d4a56514-62d5-4bf2-9027-e559152ab3c5" />

![Розпіновка](images/pinout_ide.png)

### 7.3 Фото готового результату (Debug/Live Expressions або UART)
> <img width="722" height="226" alt="image" src="https://github.com/user-attachments/assets/88710d3d-949b-4c7e-a742-1580f2cc2167" />

![Готовий результат](images/result.jpg)

---

