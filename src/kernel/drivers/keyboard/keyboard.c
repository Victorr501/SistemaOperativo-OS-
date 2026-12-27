#include "keyboard.h"
#include "arch/interrupts.h"
#include "arch/io.h"

#include <stdint.h>

#define KEYBOARD_IRQ         1
#define KEYBOARD_DATA_PORT   0x60
#define KEYBOARD_STATUS_PORT 0x64
#define STATUS_OUTPUT_FULL   0x01

#define KBD_BUFFER_SIZE 256
#define KEYMAP_SIZE     0x57    // Último scancode con carácter: 0x56, la tecla < >

#define SCANCODE_RELEASED    0x80   // Bit 7: la tecla se ha soltado
#define SCANCODE_EXTENDED    0xE0   // El byte siguiente pertenece a una tecla extendida
#define SCANCODE_LEFT_SHIFT  0x2A
#define SCANCODE_RIGHT_SHIFT 0x36
#define SCANCODE_ALT         0x38   // Con el prefijo extendido es AltGr
#define SCANCODE_CAPS_LOCK   0x3A

// Distribución española (ISO), scancodes del Set 1. Las teclas a 0 se ignoran, también
// las que no existen en ASCII, como la eñe o las tildes.
static const char keymap_normal[KEYMAP_SIZE] = {
    [0x02] = '1', [0x03] = '2', [0x04] = '3', [0x05] = '4', [0x06] = '5',
    [0x07] = '6', [0x08] = '7', [0x09] = '8', [0x0A] = '9', [0x0B] = '0',
    [0x0C] = '\'', [0x0E] = '\b',
    [0x10] = 'q', [0x11] = 'w', [0x12] = 'e', [0x13] = 'r', [0x14] = 't',
    [0x15] = 'y', [0x16] = 'u', [0x17] = 'i', [0x18] = 'o', [0x19] = 'p',
    [0x1A] = '`', [0x1B] = '+', [0x1C] = '\n',
    [0x1E] = 'a', [0x1F] = 's', [0x20] = 'd', [0x21] = 'f', [0x22] = 'g',
    [0x23] = 'h', [0x24] = 'j', [0x25] = 'k', [0x26] = 'l',
    [0x2C] = 'z', [0x2D] = 'x', [0x2E] = 'c', [0x2F] = 'v', [0x30] = 'b',
    [0x31] = 'n', [0x32] = 'm', [0x33] = ',', [0x34] = '.', [0x35] = '-',
    [0x39] = ' ', [0x56] = '<'
};

static const char keymap_shift[KEYMAP_SIZE] = {
    [0x02] = '!', [0x03] = '"', [0x05] = '$', [0x06] = '%',
    [0x07] = '&', [0x08] = '/', [0x09] = '(', [0x0A] = ')', [0x0B] = '=',
    [0x0C] = '?', [0x0E] = '\b',
    [0x10] = 'Q', [0x11] = 'W', [0x12] = 'E', [0x13] = 'R', [0x14] = 'T',
    [0x15] = 'Y', [0x16] = 'U', [0x17] = 'I', [0x18] = 'O', [0x19] = 'P',
    [0x1A] = '^', [0x1B] = '*', [0x1C] = '\n',
    [0x1E] = 'A', [0x1F] = 'S', [0x20] = 'D', [0x21] = 'F', [0x22] = 'G',
    [0x23] = 'H', [0x24] = 'J', [0x25] = 'K', [0x26] = 'L',
    [0x2C] = 'Z', [0x2D] = 'X', [0x2E] = 'C', [0x2F] = 'V', [0x30] = 'B',
    [0x31] = 'N', [0x32] = 'M', [0x33] = ';', [0x34] = ':', [0x35] = '_',
    [0x39] = ' ', [0x56] = '>'
};

static const char keymap_altgr[KEYMAP_SIZE] = {
    [0x02] = '|', [0x03] = '@', [0x04] = '#', [0x05] = '~',
    [0x1A] = '[', [0x1B] = ']', [0x28] = '{', [0x29] = '\\', [0x2B] = '}'
};

// Búfer circular: head solo lo cambia la IRQ y tail solo lo cambia el lector.
// Está vacío si head == tail; por eso siempre queda un hueco sin usar.
static char kbd_buffer[KBD_BUFFER_SIZE];
static volatile uint32_t head = 0;
static volatile uint32_t tail = 0;

// Estado de los modificadores: solo lo usa la IRQ
static int left_shift = 0;
static int right_shift = 0;
static int altgr = 0;
static int caps_lock = 0;
static int extended = 0;

static void buffer_put(char c) {
    uint32_t next = (head + 1) % KBD_BUFFER_SIZE;

    // Lleno: se descarta la tecla nueva
    if (next == tail) {
        return;
    }

    // Guardar antes de avanzar: el lector no debe ver una posición sin escribir
    kbd_buffer[head] = c;
    head = next;
}

static char translate(uint8_t code) {
    if (code >= KEYMAP_SIZE) {
        return 0;
    }

    if (altgr) {
        return keymap_altgr[code];
    }

    int shift = left_shift || right_shift;
    char c = keymap_normal[code];

    // Bloq Mayús solo afecta a las letras, y Shift lo invierte
    if (caps_lock && c >= 'a' && c <= 'z') {
        shift = !shift;
    }

    return shift ? keymap_shift[code] : c;
}

static void handle_scancode(uint8_t scancode) {
    if (scancode == SCANCODE_EXTENDED) {
        extended = 1;
        return;
    }

    int pressed = (scancode & SCANCODE_RELEASED) == 0;
    uint8_t code = scancode & (uint8_t)~SCANCODE_RELEASED;

    // De las extendidas solo interesa AltGr. Hay que ignorar el resto: algunas envían
    // E0 2A, que sin el prefijo parecería un Shift pulsado.
    if (extended) {
        extended = 0;
        if (code == SCANCODE_ALT) {
            altgr = pressed;
        }
        return;
    }

    if (code == SCANCODE_LEFT_SHIFT) {
        left_shift = pressed;
        return;
    }

    if (code == SCANCODE_RIGHT_SHIFT) {
        right_shift = pressed;
        return;
    }

    if (!pressed) {
        return;
    }

    if (code == SCANCODE_CAPS_LOCK) {
        caps_lock = !caps_lock;
        return;
    }

    char c = translate(code);
    if (c != 0) {
        buffer_put(c);
    }
}

static void keyboard_irq(const InterruptFrame *frame) {
    (void)frame;
    handle_scancode(inb(KEYBOARD_DATA_PORT));
}

void keyboard_init(void) {
    interrupts_register(IRQ_BASE + KEYBOARD_IRQ, keyboard_irq);

    // Un byte pendiente de antes impediría que llegaran nuevas interrupciones.
    // El límite evita un bucle infinito si el controlador no responde.
    for (int i = 0; i < 16 && (inb(KEYBOARD_STATUS_PORT) & STATUS_OUTPUT_FULL); i++) {
        inb(KEYBOARD_DATA_PORT);
    }

    irq_unmask(KEYBOARD_IRQ);
}

int keyboard_has_char(void) {
    return head != tail;
}

char keyboard_getchar(void) {
    // Comprobar sin interrupciones: si la tecla llegara justo antes de dormir,
    // la CPU no despertaría hasta la siguiente
    interrupts_disable();
    while (!keyboard_has_char()) {
        interrupts_wait();
        interrupts_disable();
    }
    interrupts_enable();

    char c = kbd_buffer[tail];
    tail = (tail + 1) % KBD_BUFFER_SIZE;
    return c;
}
