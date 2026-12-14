#ifndef BUTTON_INPUT_H
#define BUTTON_INPUT_H

#define BUTTON_KEY0 (1U << 0)
#define BUTTON_KEY1 (1U << 1)
#define BUTTON_KEY2 (1U << 2)
#define BUTTON_KEY3 (1U << 3)

/* Map the physical pushbutton registers. */
int button_input_start(void);

/* Return a bitmask of currently pressed buttons. */
unsigned int button_input_read(void);

/* Release the hardware mapping. */
void button_input_stop(void);

#endif
