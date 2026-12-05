#ifndef SDR_MANAGER_H
#define SDR_MANAGER_H

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SDR_MAX_DEVICES   8
#define SDR_NAME_MAXLEN   128

typedef struct {
    int      index;                     /* indice interno del dispositivo   */
    char     name[SDR_NAME_MAXLEN];      /* nombre/serial reportado por el HW */
    bool     available;                  /* true si esta conectado ahora     */
} sdr_device_info_t;

typedef struct {
    bool     connected;
    uint32_t frequency_hz;   /* frecuencia sintonizada actual              */
    uint32_t sample_rate_hz; /* tasa de muestreo IQ                        */
    int      gain_tenths_db; /* ganancia en decimas de dB (-1 = auto)      */
    bool     bias_tee_on;    /* alimentacion del LNA via bias-tee          */
} sdr_status_t;

/* Callback invocado cada vez que llega un bloque de muestras IQ (int8 pairs I,Q) */
typedef void (*sdr_iq_callback_t)(const uint8_t *buf, uint32_t len, void *ctx);

/* Inicializa el subsistema. Debe poder llamarse sin que haya ningun SDR
 * conectado: la app sigue viva y sdr_scan_devices() se puede reintentar
 * cuando el usuario conecte el dongle (hot-plug). */
void sdr_manager_init(void);
void sdr_manager_shutdown(void);

/* Escanea dispositivos disponibles ahora mismo. Devuelve cuantos encontro. */
int  sdr_scan_devices(sdr_device_info_t *out_list, int max_devices);

/* Abre/cierra un dispositivo por indice (el que devolvio sdr_scan_devices) */
bool sdr_open(int device_index);
void sdr_close(void);

bool sdr_set_frequency(uint32_t freq_hz);
bool sdr_set_sample_rate(uint32_t rate_hz);
bool sdr_set_gain(int gain_tenths_db); /* -1 = ganancia automatica */
bool sdr_set_bias_tee(bool enable);    /* alimenta LNA por el coaxial */

bool sdr_start_streaming(sdr_iq_callback_t cb, void *ctx);
void sdr_stop_streaming(void);

sdr_status_t sdr_get_status(void);

#ifdef __cplusplus
}
#endif

#endif /* SDR_MANAGER_H */
