[BITS 16]                           ; La Bios arranca siempre en Modo Real de 16 bits
[ORG 0x7C00]                        ; La Bios carga este sector en la dirección física 0x7C00

start:
    ; Inicializar registros de segmento a 0 para evitar direcciones basura
    xor ax, ax                      ; AX = 0
    mov ds, ax                      ; Data Segment = 0
    mov es, ax                      ; Extra Segement = 0
    mov ss, ax                      ; Stack Segment = 0
    mov sp, 0x7C00                  ; La pila crece hacia abajo desde 0x7C00 sin pisar el código

    ; Apunta SI al inicio de nuestro mensaje
    mov si, mensaje

impirmir_bucle:
    lodsb                           ; Carga en AL el byte apuntado por [SI] e incrementa SI
    or al, al                       ; Comprueba si AL == 0 (fin de cadena)
    jz detener                      ; Si es 0, salta a detener

    mov ah, 0x0E                    ; Función 0x0E de BIOS: imprimir carácter en modo teletipo
    mov bh, 0x00                    ; Pagian de video 0
    int 0x10                        ; Llamada a la interrupción de video de la BIOS
    jmp impirmir_bucle              ; Repetir con el siguiente carácter

detener:
    cli                             ; Desactivar interrupciones
    hlt                             ; Detener la CPU hasta la próxima interrupción

mensaje:
    db 'Hola Mundo!', 0             ; Cadena terminada en bythe nulo (0)

; Rellenar con ceros hasta llegar exactamente el byte 510
times 510 - ($ - $$) db 0

; Firma mágica obligatoria de arranque  (bytes 511 y 512)
dw 0xAA55