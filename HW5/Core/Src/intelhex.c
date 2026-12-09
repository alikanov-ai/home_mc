/*
 * intelhex.c
 *
 *  Created on: 6 дек. 2026 г.
 *      Author: alexey
 */

#include "stdio.h"
#include "usbd_cdc_if.h"
#include "inttypes.h"

/**
 * @brief Формирует одну строку Intel HEX
 * @param buf Буфер для записи строки
 * @param addr Адрес (младшие 16 бит)
 * @param type Тип записи (00-данные, 01-EOF, 04-расширенный адрес)
 * @param data Указатель на данные
 * @param len Длина данных в байтах
 */
void format_hex_line(uint8_t *buf, uint16_t addr, uint8_t type, const uint8_t *data, uint8_t len) {
	// Контрольная сумма = длина + старший байт адреса + младший байт адреса + тип (и позже + данные)
    uint8_t sum = len + (addr >> 8) + (addr & 0xFF) + type;
    buf[0] = ':'; // Начало строки
    sprintf((char*)&buf[1], "%02X%04X%02X", len, addr, type); // Форматирование заголовка строки: длина, адрес и тип
    // Цикл записи данных
    for (uint8_t i = 0; i < len; i++) {
        sprintf((char*)&buf[9 + i*2], "%02X", data[i]); // Запись байта данных в HEX-формате
        sum += data[i]; // Складываем все байты строки
    }
    uint8_t cs = (~sum + 1) & 0xFF; // Контрольная сумма
    sprintf((char*)&buf[9 + len*2], "%02X\r\n", cs);
}

/**
 * @brief Обрабатывает команду get_hex
 * @param rx_buf Буфер с полученной командой
 */
void process_get_hex(uint8_t *rx_buf) {
    uint32_t addr, len;

    rx_buf[APP_RX_DATA_SIZE - 1] = '\0'; // Добавляем терминатор для безопасности

    if (sscanf((char*)rx_buf, "get_hex %lx %lx", &addr, &len) != 2) return; // Парсим команду

    uint8_t tx_buf[128]; // Переменная для строки HEX
    uint16_t tx_len;     // Длина сформированной строки для функции отправки USB

    // 1. Расширенный линейный адрес (тип 04)
    // Сдвигаем адрес вправо на 16 бит и маскируем, чтобы получить старшую половину адреса
    uint16_t upper_addr = (addr >> 16) & 0xFFFF;
    uint8_t upper_bytes[2] = {(upper_addr >> 8) & 0xFF, upper_addr & 0xFF}; // Разбиваем 16-битное число на два байта
    format_hex_line(tx_buf, 0, 0x04, upper_bytes, 2); // Формируем строку Intel HEX
    tx_len = 17; // (1 символ : + 2 длина + 4 адрес + 2 тип + 4 данные + 2 контрольная сумма + 2 символа \r\n = 17)
    CDC_Transmit_FS(tx_buf, tx_len); // Отправляем
    // USB CDC работает асинхронно. Важно, чтобы CDC_Transmit_FS завершила работу перед следующим ее запуском.
    HAL_Delay(10); // Задержка дает время на физическую отправку данных

    // 2. Данные (максимум 16 байт в строке)
    // Инициализируем счетчики
    uint32_t current_addr = addr; // Отслеживает текущий читаемый адрес
    uint32_t remaining = len; // Сколько байт осталось прочитать из запрошенного количества
    // Цикл работает, пока не прочитаем все запрошенные байты
    while (remaining > 0) {
      uint8_t chunk = (remaining > 16) ? 16 : remaining; // Размер куска для текущей итерации
      uint16_t lower_addr = current_addr & 0xFFFF; // Извлекаем младшие 16 бита адреса для записи в HEX-строку
      format_hex_line(tx_buf, lower_addr, 0x00, (uint8_t*)current_addr, chunk); // Формируем строку Intel HEX
      tx_len = 13 + chunk * 2; // ":LLAAAA00[DD...]CC\r\n"
      CDC_Transmit_FS(tx_buf, tx_len); // Отправляем
      HAL_Delay(10);
      current_addr += chunk;
      remaining -= chunk;
    }

    // 3. EOF (тип 01)
    format_hex_line(tx_buf, 0, 0x01, NULL, 0);
    tx_len = 13; // ":00000001FF\r\n"
    CDC_Transmit_FS(tx_buf, tx_len);
}
