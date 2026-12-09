/*
 * intelhex.h
 *
 *  Created on: 6 дек. 2026 г.
 *      Author: alexey
 */

#ifndef INC_INTELHEX_H_
#define INC_INTELHEX_H_

void format_hex_line(uint8_t *buf, uint16_t addr, uint8_t type, const uint8_t *data, uint8_t len);
void process_get_hex(uint8_t *rx_buf);

#endif /* INC_INTELHEX_H_ */
